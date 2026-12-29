#include "typeface.h"
#include <cairo/cairo-ft.h>
#include <fontconfig/fontconfig.h>
#include <glib.h>
#include <string.h>

static const unsigned char geist_regular[] =
#include "fonts/Geist-Regular.inc"
;
static const unsigned char geist_bold[] =
#include "fonts/Geist-Bold.inc"
;
static char selected_family[129]="Geist";
static int selected_scale=100,selected_mode;
static cairo_font_face_t *bundled[2],*selected[2];
static bool bundled_attempted[2],selected_attempted[2];
static FT_Library library;
static bool library_attempted;
static cairo_user_data_key_t embedded_face_key;
static GPtrArray *families;

bool typeface_family_valid(const char*family){
    if(!family||!*family||strlen(family)>=sizeof selected_family||!g_utf8_validate(family,-1,NULL))return false;
    for(const char*p=family;*p;p=g_utf8_next_char(p))if(g_unichar_iscntrl(g_utf8_get_char(p)))return false;
    return true;
}
static bool family_equal(const char*a,const char*b){
    if(!a||!b)return false;
    char*x=g_utf8_casefold(a,-1),*y=g_utf8_casefold(b,-1);
    bool same=x&&y&&!strcmp(x,y);g_free(x);g_free(y);return same;
}
void typeface_configure(const char*family,int scale){
    const char*name=typeface_family_valid(family)?family:"System";
    int mode=family_equal(name,"Geist")?0:family_equal(name,"System")?1:2;
    if(mode<2)name=mode?"System":"Geist";
    if(strcmp(selected_family,name)){
        g_strlcpy(selected_family,name,sizeof selected_family);
        for(int i=0;i<2;i++){
            if(selected[i])cairo_font_face_destroy(selected[i]);
            selected[i]=NULL;selected_attempted[i]=false;
        }
    }
    selected_mode=mode;selected_scale=CLAMP(scale,90,115);
}
static void free_embedded_face(void*p){if(p)FT_Done_Face((FT_Face)p);}
static cairo_font_face_t* embedded(int b){
    if(bundled_attempted[b])return bundled[b];
    bundled_attempted[b]=true;
    if(!library_attempted){library_attempted=true;if(FT_Init_FreeType(&library))library=NULL;}
    if(!library)return NULL;
    const unsigned char*bytes=b?geist_bold:geist_regular;FT_Long len=(FT_Long)(b?sizeof geist_bold-1:sizeof geist_regular-1);
    FT_Face ft=NULL;if(FT_New_Memory_Face(library,bytes,len,0,&ft))return NULL;
    cairo_font_face_t*face=cairo_ft_font_face_create_for_ft_face(ft,0);
    if(cairo_font_face_status(face)!=CAIRO_STATUS_SUCCESS||cairo_font_face_set_user_data(face,&embedded_face_key,ft,free_embedded_face)!=CAIRO_STATUS_SUCCESS){cairo_font_face_destroy(face);FT_Done_Face(ft);return NULL;}
    bundled[b]=face;return face;
}
static FcCharSet* required_chars(void){
    FcCharSet*c=FcCharSetCreate();if(!c)return NULL;
    for(FcChar32 cp=32;cp<127;cp++)FcCharSetAddChar(c,cp);
    for(FcChar32 cp=0x410;cp<0x450;cp++)FcCharSetAddChar(c,cp);
    FcCharSetAddChar(c,0x401);FcCharSetAddChar(c,0x451);FcCharSetAddChar(c,0x2026);return c;
}
static bool pattern_family(FcPattern*p,const char*family){
    FcChar8*name=NULL;for(int i=0;FcPatternGetString(p,FC_FAMILY,i,&name)==FcResultMatch;i++)if(family_equal((const char*)name,family))return true;
    return false;
}
static cairo_font_face_t* installed(int b){
    if(selected_attempted[b])return selected[b];
    selected_attempted[b]=true;
    FcPattern*p=FcPatternBuild(NULL,FC_FAMILY,FcTypeString,(const FcChar8*)selected_family,FC_WEIGHT,FcTypeInteger,b?FC_WEIGHT_BOLD:FC_WEIGHT_REGULAR,FC_SLANT,FcTypeInteger,FC_SLANT_ROMAN,NULL);
    FcCharSet*required=required_chars();if(!p||!required){if(p)FcPatternDestroy(p);if(required)FcCharSetDestroy(required);return NULL;}
    FcPatternAddCharSet(p,FC_CHARSET,required);FcConfigSubstitute(NULL,p,FcMatchPattern);FcDefaultSubstitute(p);
    FcResult result;FcPattern*match=FcFontMatch(NULL,p,&result);FcPatternDestroy(p);
    FcCharSet*chars=NULL;
    if(match&&pattern_family(match,selected_family)&&FcPatternGetCharSet(match,FC_CHARSET,0,&chars)==FcResultMatch&&FcCharSetIsSubset(required,chars)){
        cairo_font_face_t*face=cairo_ft_font_face_create_for_pattern(match);
        if(cairo_font_face_status(face)==CAIRO_STATUS_SUCCESS)selected[b]=face;else cairo_font_face_destroy(face);
    }
    if(match)FcPatternDestroy(match);
    FcCharSetDestroy(required);return selected[b];
}
static cairo_font_face_t* chosen(int b){
    if(selected_mode==0)return embedded(b);
    if(selected_mode==1)return NULL;
    return installed(b);
}
const char*typeface_effective(int bold){return chosen(!!bold)?selected_family:"System";}
static void system_font(cairo_t*c,double size,int bold,int mono){
    static const char*preferred[2][2];int m=!!mono,b=!!bold;
    if(!preferred[m][b]){
        const char*normal[]={"sans-serif","Noto Sans","DejaVu Sans","Liberation Sans"};
        const char*fixed[]={"monospace","Noto Sans Mono","DejaVu Sans Mono","Liberation Mono"};
        const char*const*choices=m?fixed:normal;preferred[m][b]=choices[0];
        for(int i=0;i<4;i++){
            cairo_select_font_face(c,choices[i],CAIRO_FONT_SLANT_NORMAL,b?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);
            cairo_glyph_t*g=NULL;int n=0;cairo_status_t result=cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(c),0,0,"AaПриветЁ",-1,&g,&n,NULL,NULL,NULL);
            bool ok=result==CAIRO_STATUS_SUCCESS&&n>0;for(int j=0;j<n;j++)if(!g[j].index)ok=false;cairo_glyph_free(g);
            if(ok){preferred[m][b]=choices[i];break;}
        }
    }
    cairo_select_font_face(c,preferred[m][b],CAIRO_FONT_SLANT_NORMAL,b?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(c,size);
}
void typeface_font(cairo_t*c,int size,int bold,int mono){
    double scaled=MAX(1.,size*(selected_scale/100.));cairo_font_face_t*face=mono?NULL:chosen(!!bold);
    if(face){cairo_set_font_face(c,face);cairo_set_font_size(c,scaled);}else system_font(c,scaled,bold,mono);
}
static gint compare_families(gconstpointer a,gconstpointer b){return g_utf8_collate(*(char*const*)a,*(char*const*)b);}
void typeface_refresh(void){
    if(families)g_ptr_array_free(families,TRUE);
    families=g_ptr_array_new_with_free_func(g_free);
    GHashTable*seen=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
    FcCharSet*required=required_chars();FcPattern*p=FcPatternCreate();FcObjectSet*set=FcObjectSetBuild(FC_FAMILY,NULL);
    FcFontSet*fonts=NULL;if(required&&p&&set){FcPatternAddCharSet(p,FC_CHARSET,required);fonts=FcFontList(NULL,p,set);}
    if(fonts)for(int i=0;i<fonts->nfont&&families->len<510;i++){
        FcChar8*f=NULL;if(FcPatternGetString(fonts->fonts[i],FC_FAMILY,0,&f)!=FcResultMatch||!typeface_family_valid((const char*)f)||family_equal((const char*)f,"Geist")||family_equal((const char*)f,"System"))continue;
        char*folded=g_utf8_casefold((const char*)f,-1);if(!folded)continue;
        if(g_hash_table_add(seen,folded))g_ptr_array_add(families,g_strdup((const char*)f));
    }
    g_hash_table_destroy(seen);
    if(fonts)FcFontSetDestroy(fonts);
    if(set)FcObjectSetDestroy(set);
    if(p)FcPatternDestroy(p);
    if(required)FcCharSetDestroy(required);
    g_ptr_array_sort(families,compare_families);g_ptr_array_insert(families,0,g_strdup("System"));g_ptr_array_insert(families,0,g_strdup("Geist"));
}
int typeface_count(void){if(!families)typeface_refresh();return (int)families->len;}
const char*typeface_name(int index){return index>=0&&index<typeface_count()?g_ptr_array_index(families,(guint)index):NULL;}
int typeface_index(const char*family){for(int i=0;i<typeface_count();i++)if(family_equal(typeface_name(i),family))return i;return -1;}
bool typeface_matches(int index,const char*query){
    const char*name=typeface_name(index);if(!name||!query||!g_utf8_validate(query,-1,NULL))return false;
    char*x=g_utf8_casefold(name,-1),*y=g_utf8_casefold(query,-1);bool match=x&&y&&strstr(x,y);g_free(x);g_free(y);return match;
}
