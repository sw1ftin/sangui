#!/usr/bin/python3
"""Install or update a verified official Sangui release without executing its contents."""
import argparse
import contextlib
import fcntl
import gzip
import hashlib
import json
import os
import pathlib
import re
import secrets
import signal
import stat
import sys
import tarfile
import tempfile

TAG = re.compile(r'v(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})')
UID = os.getuid()
MAX_ARCHIVE = 64 * 1024 * 1024
MAX_TAR = 96 * 1024 * 1024
MAX_MEMBER = 32 * 1024 * 1024
HELPER_FILE = 'usr/lib/sangui/sangui-update-apply'
METADATA = 'RELEASE-METADATA.txt'
RECEIPT = '.local/share/sangui/install-receipt.json'
SHELL = 'usr/bin/sangui'
DATA_FILES = ('applications/sangui.settings.desktop', 'applications/sangui.agent-hub.desktop',
              'icons/hicolor/scalable/apps/sangui.svg', 'icons/hicolor/scalable/apps/sangui-settings.svg',
              'icons/hicolor/scalable/apps/sangui-agent-hub.svg', 'sangui/wallpapers/pulse.jpg',
              'sangui/wallpapers/pulse-angular.jpg', 'licenses/sangui/LICENSE',
              'licenses/sangui/THIRD_PARTY_NOTICES.md', 'licenses/sangui/blood/LICENSE',
              'licenses/sangui/blood/THIRD-PARTY-NOTICES.md', 'licenses/sangui/blood/UNICODE-LICENSE.txt')
ALLOWED = {'usr/share/' + name for name in DATA_FILES} | {HELPER_FILE, SHELL, 'usr/bin/sangui-lock', METADATA,
                                                         'README.md', 'RELEASE-NOTES.md'}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def version(tag):
    match = TAG.fullmatch(tag or '')
    require(match, 'Expected vX.Y.Z')
    return tuple(map(int, match.groups()))


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_bounded(stream, limit):
    data = stream.read(limit + 1)
    require(len(data) <= limit, 'File exceeds size limit')
    return data


def load_archive(path, wanted_sha, tag, commit):
    require(re.fullmatch('[0-9a-f]{64}', wanted_sha or ''), 'Missing trusted SHA256')
    require(re.fullmatch('[0-9a-f]{40}', commit or ''), 'Missing trusted commit')
    stem = f'sangui-{tag}-linux-x86_64'
    require(pathlib.Path(path).name == stem + '.tar.gz', 'Wrong archive filename')
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, 'rb') as source:
        require(stat.S_ISREG(os.fstat(source.fileno()).st_mode), 'Expected regular archive')
        data = read_bounded(source, MAX_ARCHIVE)
    require(sha(data) == wanted_sha, 'Archive checksum mismatch')
    files = {}
    permitted_dirs = {stem}
    for name in ALLOWED:
        permitted_dirs.update(str(parent) for parent in pathlib.PurePosixPath(stem, name).parents if str(parent) != '.')
    seen = set()
    # Verify a single immutable in-memory copy, cap uncompressed size before parsing.
    with tempfile.TemporaryFile() as raw:
        import io
        with gzip.GzipFile(fileobj=io.BytesIO(data)) as compressed:
            remaining = MAX_TAR
            while True:
                chunk = compressed.read(min(1024 * 1024, remaining + 1))
                require(len(chunk) <= remaining, 'Archive exceeds uncompressed limit')
                if not chunk:
                    break
                raw.write(chunk)
                remaining -= len(chunk)
        raw.seek(0)
        with tarfile.open(fileobj=raw, mode='r:') as archive:
            for member in archive:
                require(member.name not in seen and not member.pax_headers and
                        member.offset_data == member.offset + 512, 'Duplicate or extended archive entry')
                seen.add(member.name)
                if member.isdir():
                    require(member.name in permitted_dirs and member.size == 0, 'Unknown archive directory')
                    continue
                require(member.type == tarfile.REGTYPE, 'Nonregular archive member')
                require(member.name.startswith(stem + '/'), 'Unexpected archive root')
                name = member.name[len(stem) + 1:]
                require(name in ALLOWED and 0 < member.size <= MAX_MEMBER, 'Unexpected archive member')
                require(not member.sparse, 'Sparse files are not allowed')
                with archive.extractfile(member) as content:
                    files[name] = read_bounded(content, MAX_MEMBER)
                require(len(files[name]) == member.size, 'Truncated member')
            raw.seek(archive.offset)
            tail = raw.read()
            require(len(tail) >= 1024 and len(tail) % 512 == 0 and not any(tail), 'Invalid archive terminator')
    require(set(files) == ALLOWED, 'Missing archive members')
    expected = f'artifact_tag={tag}\nversion={tag}\ncommit={commit}\norigin=official-release\nofficial=1\n'.encode()
    require(files[METADATA] == expected, 'Release metadata mismatch')
    return files


class LocalTree:
    def __init__(self, stack):
        require(UID != 0, 'Never run the release installer as root')
        self.stack = stack
        home = pathlib.Path(os.environ.get('HOME', ''))
        data = pathlib.Path(os.environ.get('XDG_DATA_HOME') or str(home / '.local/share'))
        require(home.is_absolute() and home != pathlib.Path('/') and home.resolve() == home, 'Unsafe HOME')
        require(data.is_absolute() and data.resolve() == data and data.is_relative_to(home), 'XDG_DATA_HOME must be within HOME without symlinks')
        self.data = str(data.relative_to(home))
        self.home = str(home)
        self.dirs = {}
        self.root = self.open_directory_absolute(home)
        self.destinations = { 'usr/share/' + name: str(pathlib.PurePosixPath(self.data, name)) for name in DATA_FILES }
        self.destinations.update({HELPER_FILE: '.local/lib/sangui/sangui-update-apply', SHELL: '.local/bin/sangui'})
        require(len(self.destinations) == len(set(self.destinations.values())) and RECEIPT not in self.destinations.values(), 'Conflicting paths')

    def owned_dir(self, fd):
        info = os.fstat(fd)
        require(info.st_uid == UID and not info.st_mode & 0o022, 'Directory is not exclusively user-writable')

    def open_directory_absolute(self, path):
        fd = os.open('/', os.O_RDONLY | os.O_DIRECTORY)
        try:
            for part in path.parts[1:]:
                next_fd = os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
                os.close(fd)
                fd = next_fd
            self.owned_dir(fd)
        except BaseException:
            os.close(fd)
            raise
        self.stack.callback(os.close, fd)
        return fd

    def parent(self, target, create=False):
        parent, name = target.rsplit('/', 1)
        if parent in self.dirs:
            return self.dirs[parent], name
        fd = self.root
        parts = pathlib.PurePosixPath(parent).parts
        for part in parts:
            require(part not in ('.', '..', '/'), 'Unsafe destination')
            if create:
                try:
                    os.mkdir(part, mode=0o755, dir_fd=fd)
                except FileExistsError:
                    pass
            child = os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
            self.stack.callback(os.close, child)
            self.owned_dir(child)
            fd = child
        self.dirs[parent] = fd
        return fd, name

    def exists(self, target):
        fd, name = self.parent(target)
        try:
            os.stat(name, dir_fd=fd, follow_symlinks=False)
        except FileNotFoundError:
            return False
        return True

    def read(self, target, expected_mode=None):
        fd, name = self.parent(target)
        handle = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=fd)
        with os.fdopen(handle, 'rb') as file:
            info = os.fstat(file.fileno())
            require(stat.S_ISREG(info.st_mode) and info.st_uid == UID and info.st_nlink == 1 and
                    not info.st_mode & 0o022, 'Unowned or linked file')
            if expected_mode is not None:
                require(stat.S_IMODE(info.st_mode) == expected_mode, 'Installed file mode changed')
            return read_bounded(file, MAX_MEMBER)

    def receipt(self, tag):
        record = json.loads(self.read(RECEIPT, 0o600))
        require(type(record) is dict and set(record) == {'schema','version','commit','archive_sha256','home','data','files'}, 'Invalid receipt')
        require(record['schema'] == 1 and record['version'] == tag and record['home'] == self.home and record['data'] == self.data,
                'Receipt does not match current install')
        require(re.fullmatch('[0-9a-f]{40}', record['commit']) and re.fullmatch('[0-9a-f]{64}', record['archive_sha256']), 'Invalid receipt identity')
        hashes = record['files']
        require(type(hashes) is dict and set(hashes) == set(self.destinations.values()), 'Invalid receipt file list')
        for member, target in self.destinations.items():
            mode = 0o755 if member in (HELPER_FILE, SHELL) else 0o644
            require(sha(self.read(target, mode)) == hashes[target], f'Installed file changed: {target}')
        return record

    def publish(self, files, record, existing):
        items = [(target, files[member], 0o755 if member in (HELPER_FILE, SHELL) else 0o644)
                 for member, target in self.destinations.items()]
        items.append((RECEIPT, (json.dumps(record, sort_keys=True) + '\n').encode(), 0o600))
        staged, committed = [], []
        try:
            for target, content, mode in items:
                fd, name = self.parent(target)
                temporary = '.sangui-install-' + secrets.token_hex(16)
                handle = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, mode, dir_fd=fd)
                staged.append((fd, name, temporary, target))
                with os.fdopen(handle, 'wb') as file:
                    os.fchmod(file.fileno(), mode)
                    file.write(content)
                    file.flush()
                    os.fsync(file.fileno())
            # Keep original content until all renames have completed. Block catchable
            # signals around the individual rename and bookkeeping pair.
            for fd, name, temporary, target in staged:
                blocked = signal.pthread_sigmask(signal.SIG_BLOCK, {signal.SIGINT, signal.SIGTERM, signal.SIGHUP})
                try:
                    previous = None
                    if existing:
                        previous = '.sangui-backup-' + secrets.token_hex(16)
                        os.link(name, previous, src_dir_fd=fd, dst_dir_fd=fd, follow_symlinks=False)
                    if existing:
                        committed.append((fd, name, previous, target))
                        os.replace(temporary, name, src_dir_fd=fd, dst_dir_fd=fd)
                    else:
                        # O_EXCL semantics at final publication: never overwrite unknown file.
                        os.link(temporary, name, src_dir_fd=fd, dst_dir_fd=fd, follow_symlinks=False)
                        committed.append((fd, name, previous, target))
                        os.unlink(temporary, dir_fd=fd)
                    os.fsync(fd)
                finally:
                    signal.pthread_sigmask(signal.SIG_SETMASK, blocked)
        except BaseException:
            # Initial links enter the journal only after successful creation.
            signal.pthread_sigmask(signal.SIG_BLOCK, {signal.SIGINT, signal.SIGTERM, signal.SIGHUP})
            for fd, name, previous, target in reversed(committed):
                try:
                    if previous is not None:
                        os.replace(previous, name, src_dir_fd=fd, dst_dir_fd=fd)
                        # Rename is a no-op if the failed publication left the original hardlink.
                        try:
                            os.unlink(previous, dir_fd=fd)
                        except FileNotFoundError:
                            pass
                    else:
                        os.unlink(name, dir_fd=fd)
                    os.fsync(fd)
                except (OSError, ValueError) as error:
                    print(f'Rollback failed for {target}: {error}; backup {previous}', file=sys.stderr)
            raise
        else:
            for fd, _, previous, _ in committed:
                if previous is not None:
                    os.unlink(previous, dir_fd=fd)
                    os.fsync(fd)
        finally:
            for fd, _, temporary, _ in staged:
                try:
                    os.unlink(temporary, dir_fd=fd)
                except FileNotFoundError:
                    pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('operation', choices=('install', 'check', 'apply'))
    parser.add_argument('--tag', required=True)
    parser.add_argument('--current-tag')
    parser.add_argument('--archive')
    parser.add_argument('--sha256')
    parser.add_argument('--commit')
    args = parser.parse_args()
    version(args.tag)
    require(sys.platform.startswith('linux') and os.uname().machine == 'x86_64', 'Only Linux x86_64 supported')
    files = None
    if args.operation != 'check':
        require(args.archive, 'Missing verified local archive')
        files = load_archive(args.archive, args.sha256, args.tag, args.commit)
    with contextlib.ExitStack() as stack:
        tree = LocalTree(stack)
        fd, _ = tree.parent(RECEIPT, create=args.operation == 'install')
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        if args.operation == 'check':
            tree.receipt(args.tag)
            return
        existing = args.operation == 'apply'
        if existing:
            require(version(args.tag) > version(args.current_tag), 'Not an upgrade')
            tree.receipt(args.current_tag)
        else:
            for target in (*tree.destinations.values(), RECEIPT):
                tree.parent(target, create=True)
                require(not tree.exists(target), f'Refusing to overwrite existing file: {target}')
        record = {'schema':1, 'version':args.tag, 'commit':args.commit, 'archive_sha256':args.sha256,
                  'home':tree.home, 'data':tree.data,
                  'files':{target:sha(files[member]) for member,target in tree.destinations.items()}}
        tree.publish(files, record, existing)
        if existing:
            print("SANGUI-RESTART-SHA256:" + sha(files[SHELL]))


def interrupted(signum, _):
    raise InterruptedError(f'Interrupted by signal {signum}')


if __name__ == '__main__':
    for sig in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        signal.signal(sig, interrupted)
    try:
        main()
    except (OSError, ValueError, TypeError, KeyError, tarfile.TarError, EOFError) as error:
        print(f'Sangui update refused: {error}', file=sys.stderr)
        sys.exit(1)
