import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import host

M = {"api": 1, "id": "hello", "name": "Hello", "capabilities": ["panel.widget"],
     "settings": {"label": {"default": "Hi", "type": "string"}}}
EVENT = {"api": 1, "kind": "render", "settings": {"label": "Hi"}, "input": ""}
OUTPUT = {"api": 1, "kind": "panel.widget", "id": "hello", "text": "Hi"}

class Protocol(unittest.TestCase):
    def test_valid(self):
        manifest = host.manifest(M)
        self.assertEqual(host.response(OUTPUT, manifest, {"panel.widget"}, EVENT), OUTPUT)

    def test_default_deny(self):
        with self.assertRaises(host.Denied):
            host.response(OUTPUT, host.manifest(M), set(), EVENT)

    def test_unknown_capability_and_manifest_path(self):
        for bad in [dict(M, capabilities=["network"]), dict(M, executable="/bin/sh")]:
            with self.assertRaises(host.Denied):
                host.manifest(bad)

    def test_malformed_and_oversize(self):
        for data in [b'{"api":1,"api":1}', b'{"a":NaN}', b"[]" , b"x" * 16385, b"\xff", b"{}\n{}"]:
            with self.assertRaises(host.Denied): host.decode(data)

    def test_cannot_execute_command(self):
        for bad in [dict(OUTPUT, argv=["/bin/sh"]), dict(OUTPUT, kind="exec"),
                    dict(OUTPUT, text="x"*257), dict(OUTPUT, id="../a")]:
            with self.assertRaises(host.Denied):
                host.response(bad, host.manifest(M), {"panel.widget"}, EVENT)

    def test_invalid_settings_and_unsolicited_event(self):
        for event in [dict(EVENT, settings={"unknown":"secret"}), dict(EVENT, kind="command")]:
            with self.assertRaises(host.Denied):
                host.event(event, host.manifest(M), {"panel.widget"})

    def test_missing_sandbox_no_execution(self):
        with patch.object(host, "BWRAP", "/definitely-unavailable"), patch.object(host.subprocess,"Popen") as popen:
            with self.assertRaises(host.Denied):
                host.run_sandbox(Path("/never-executed"), b"{}\n")
            popen.assert_not_called()

    def test_bounded_subprocess(self):
        for body in ["sleep 30", "printf '%020000d' 0"]:
            with self.assertRaises(host.Denied):
                host._bounded(["/bin/sh","-c",body], b"", (), timeout=.1)


class Security(unittest.TestCase):
    def test_artifact_digest_mismatch_no_launch(self):
        with tempfile.TemporaryDirectory() as td:
            p = Path(td)/"test"
            p.write_bytes(b"\x7fELF synthetic")
            with patch.object(host, "BWRAP", "/bin/true"), patch.object(host.os, "geteuid", return_value=1000), patch.object(host, "_bounded") as run:
                with self.assertRaisesRegex(host.Denied, "artifact changed"):
                    host.run_sandbox(p, b"", "wrong")
                run.assert_not_called()

    def test_install_confirmation_before_source_read(self):
        with self.assertRaisesRegex(host.Denied, "confirmation"):
            host.install(Path("/never-read"), Path("/never-create"), Path("/never-start"), False)

    def test_install_reused_cache_has_distinct_workspace_databases(self):
        source = Path(__file__).parents[1] / "examples/panel"
        roots = {}
        def build(argv, *, env, cwd, **kwargs):
            db = Path(argv[2])
            previous = roots.setdefault(db, cwd)
            self.assertEqual(previous, cwd, "compiler database reused for a different source root")
            self.assertEqual(Path(env["XDG_CACHE_HOME"]), cache)
            self.assertEqual(db.parent, cwd.parent)
            Path(argv[-1]).write_bytes(b"\x7fELF synthetic")
        with tempfile.TemporaryDirectory() as td:
            directory = Path(td)
            cache = directory / "cache"
            compiler = directory / "blood"
            compiler.touch()
            with patch.object(host.os, "geteuid", return_value=1000), \
                 patch.object(host.subprocess, "check_output", return_value=b"blood 0.0.28 (fixture)"), \
                 patch.object(host.subprocess, "run", side_effect=build):
                for name in ("one", "two"):
                    host.install(source, directory/name, compiler, True, cache=cache)
            self.assertEqual(len(roots), 2)
            self.assertTrue(all(not db.exists() for db in roots))

    def test_read_refuses_symlink_and_fifo(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/"file"
            p.write_text("{}")
            link=p.with_name("link")
            link.symlink_to(p)
            with self.assertRaises(OSError):
                host.read_cap(link)
            pipe=p.with_name("pipe")
            os.mkfifo(pipe)
            with self.assertRaises(host.Denied):
                host.read_cap(pipe)

    def test_no_hidden_or_control_characters(self):
        for val in ["\x00", "\x1b[31m", "\u202e", "\ud800"]:
            with self.assertRaises(host.Denied):
                host.response(dict(OUTPUT,text=val),host.manifest(M),{"panel.widget"},EVENT)

    def test_scoped_menu_and_quick_run(self):
        m=host.manifest(dict(M, capabilities=["menu.items", "quick-run", "commands"]))
        grants={"menu.items","commands","quick-run"}
        menu={"api":1,"kind":"menu.items","id":"hello","items":[{"id":"about","label":"About"}]}
        req=dict(EVENT,kind="menu")
        self.assertEqual(host.response(menu,m,grants,req),menu)
        with self.assertRaises(host.Denied):
            host.response(dict(menu,items=menu["items"]*2),m,grants,req)
        with self.assertRaises(host.Denied):
            host.response(menu,m,{"quick-run"},req)
        qr=dict(OUTPUT,kind="quick-run.result",text="suggestion")
        self.assertEqual(host.response(qr,m,grants,dict(EVENT,kind="quick-run",input="hello")),qr)

if __name__ == "__main__": unittest.main()
