/* Synthetic Cairo benchmark using the actual frozen-view renderer:
 * cc -O2 -ffunction-sections -Wl,--gc-sections tests/screenshot_perf.c native/editor.c \
 *    $(pkg-config --cflags --libs cairo) -lm -o /tmp/shot-perf
 * /tmp/shot-perf old low; /tmp/shot-perf new low
 * /tmp/shot-perf old high; /tmp/shot-perf new high
 * Compares a drag on one output, not live Wayland FPS.
 */
#include "../native/editor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>
static void view(cairo_surface_t*d,cairo_surface_t*s,int x,int y,int w,int h,int n) {
    cairo_t*c=cairo_create(d);
    int dw=cairo_image_surface_get_width(d),dh=cairo_image_surface_get_height(d);
    editor_capture_view(c,s,x,y,w,h,dw,dh);
    cairo_rectangle(c,0,0,dw,dh);cairo_rectangle(c,10+n,20,600,480);
    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
    cairo_set_source_rgba(c,0,0,0,.48);cairo_fill(c);
    assert(cairo_status(c)==CAIRO_STATUS_SUCCESS);cairo_destroy(c);cairo_surface_flush(d);
}
static double cpu(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec/1e9;}
int main(int argc,char**argv){
    assert(argc==3);int optimized=!strcmp(argv[1],"new"),high=!strcmp(argv[2],"high");
    cairo_surface_t*src=cairo_image_surface_create(CAIRO_FORMAT_RGB24,7680,2160);
    cairo_t*c=cairo_create(src);cairo_set_source_rgb(c,.35,.55,.72);cairo_paint(c);cairo_destroy(c);
    cairo_surface_t*a=cairo_image_surface_create(CAIRO_FORMAT_RGB24,1920,1080);
    cairo_surface_t*b=cairo_image_surface_create(CAIRO_FORMAT_RGB24,3840,2160);
    cairo_surface_t*cache=NULL;
    if(optimized){
        cache=cairo_image_surface_create(CAIRO_FORMAT_RGB24,1920,1080);
        c=cairo_create(cache);editor_capture_view(c,src,0,0,3840,2160,1920,1080);cairo_destroy(c);
    }
    view(a,src,0,0,3840,2160,0);view(b,src,3840,0,3840,2160,0);
    /* Both outputs already painted; 120 mouse samples from one output.
       Old loop redraws both outputs on each sample; new loop redraws only the
       affected output, reading its cached scaled view. Both use identical Cairo. */
    double start=cpu();
    for(int n=0;n<120;n++){
        if(optimized){if(high)view(b,src,3840,0,3840,2160,n);else view(a,cache,0,0,1920,1080,n);}
        else{view(a,src,0,0,3840,2160,n);view(b,src,3840,0,3840,2160,n);}
    }
    double elapsed=cpu()-start;struct rusage ru;getrusage(RUSAGE_SELF,&ru);
    printf("%s %s: %.2f ms/sample CPU, peak RSS %ld KiB (120 samples)\n",argv[1],argv[2],elapsed*1000/120,ru.ru_maxrss);
    if(cache)cairo_surface_destroy(cache);cairo_surface_destroy(a);cairo_surface_destroy(b);cairo_surface_destroy(src);
}
