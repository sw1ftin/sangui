/* Native Cairo design fixture only. It cannot read input or start authentication. */
#include "../../native/ui.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static void seal(cairo_t*c,double x,double y){
 cairo_set_source_rgb(c,.96,.56,.64);cairo_set_line_width(c,1.9);
 cairo_arc(c,x+10,y+9,6.0,3.141592653589793,0);cairo_stroke(c);
 ui_fill(c,x+1,y+9,18,14,4,0xf48fa4);ui_fill(c,x+8,y+13,4,6,2,0x151720);
}
int main(int argc,char**argv){
 if(argc!=3)return 2;int scale=atoi(argv[1]);if(scale<1||scale>2)return 2;
 const int w=500,h=352;
 cairo_surface_t*s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w*scale,h*scale);assert(cairo_surface_status(s)==CAIRO_STATUS_SUCCESS);
 cairo_t*c=cairo_create(s);cairo_scale(c,scale,scale);
 ui_fill(c,0,0,w,h,0,0x181a24);ui_outline(c,.5,.5,w-1,h-1,12,1,0x3e414e);
 seal(c,23,24);ui_text(c,"System authorization",56,20,28,21,1,0xf5f2f7);
 ui_text(c,"Design preview · cannot authenticate",56,47,20,12,0,0xf48fa4);
 ui_text(c,"Confirm a system operation",24,84,28,16,1,0xf5f2f7);
 ui_text(c,"The requesting action and eligible identity appear here.",24,112,22,12,0,0xb4b8cb);
 ui_fill(c,24,144,452,61,8,0x252835);
 ui_text(c,"Action",36,148,22,12,1,0xb4b8cb);ui_mono(c,"org.example.sangui.preview",36,174,25,12,0,0xe5e2ea);
 ui_fill(c,24,217,452,42,8,0x141620);ui_outline(c,24,217,452,42,8,1,0x3e414e);
 ui_text(c,"Secure input not connected",38,217,42,13,0,0x8d91a4);
 ui_fill(c,24,281,452,1,0,0x343744);
 ui_fill(c,270,296,88,34,7,0x2d303d);ui_center(c,"Cancel",270,296,88,34,13,1,0xb4b8cb);
 ui_fill(c,368,296,108,34,7,0x34313e);ui_center(c,"Unavailable",368,296,108,34,12,1,0x8d91a4);
 cairo_destroy(c);cairo_surface_flush(s);cairo_status_t rc=cairo_surface_write_to_png(s,argv[2]);cairo_surface_destroy(s);if(rc!=CAIRO_STATUS_SUCCESS){fputs("Failed to save preview\n",stderr);return 1;}return 0;
}
