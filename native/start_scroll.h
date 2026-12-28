#ifndef SANGUI_START_SCROLL_H
#define SANGUI_START_SCROLL_H
#include <stdint.h>
/* Thin C ABI adapters: implementation is src/launcher/start/start_grid.blood. */
typedef struct {int width,height,top,viewport,cols,cell_w,cell_h,count,rows,content,max_scroll,gutter;} StartGrid;
typedef struct {int y,height;} StartThumb;
void sangui_shm_start_blood_layout(int32_t w,int32_t h,int32_t count,int32_t query,int32_t*out,uint64_t len);
int32_t sangui_shm_start_blood_op(int32_t w,int32_t h,int32_t count,int32_t query,int32_t op,int32_t a,int32_t b,int32_t c);
int32_t sangui_shm_start_blood_content_height(int32_t base,int32_t query,int32_t count);
double sangui_shm_start_blood_easing(double from,double target,double elapsed);
int32_t sangui_shm_start_blood_catalog_order(const int32_t*ranks,uint64_t len,int32_t*out,uint64_t out_len);
int32_t sangui_shm_start_blood_drag_mode(int32_t source,int32_t target,int32_t source_item,int32_t target_item,int32_t dx,int32_t dy,int32_t w,int32_t h);
int32_t sangui_shm_start_blood_drag_slot(int32_t i,int32_t source,int32_t target,int32_t mode);
int32_t sangui_shm_start_blood_order(int32_t count,int32_t source,int32_t target,int32_t mode,int32_t*out,uint64_t len);
static inline StartGrid start_grid_layout(int w,int h,int count,int query){
 int32_t a[12]={0};sangui_shm_start_blood_layout(w,h,count,query,a,12);
 return (StartGrid){a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11]};
}
static inline int start_grid_op(StartGrid g,int op,int a,int b,int c){return sangui_shm_start_blood_op(g.width,g.height,g.count,g.cell_h==48,op,a,b,c);}
static inline int start_grid_index(StartGrid g,int x,int y,int scroll){return start_grid_op(g,0,x,y,scroll);}
static inline int start_grid_first(StartGrid g,int scroll){return start_grid_op(g,1,scroll,0,0);}
static inline int start_grid_last(StartGrid g,int scroll){return start_grid_op(g,2,scroll,0,0);}
static inline int start_grid_ensure(StartGrid g,int scroll,int i){return start_grid_op(g,3,scroll,i,0);}
static inline StartThumb start_grid_thumb(StartGrid g,int scroll){return (StartThumb){start_grid_op(g,4,scroll,0,0),start_grid_op(g,5,scroll,0,0)};}
static inline int start_grid_thumb_offset(StartGrid g,int y,int anchor){return start_grid_op(g,6,y,anchor,0);}
static inline int start_grid_selection(StartGrid g,int selected,int key){return start_grid_op(g,7,selected,key,0);}
static inline int start_grid_scrollbar_hit(StartGrid g,int x,int y){return start_grid_op(g,8,x,y,0);}
#endif
