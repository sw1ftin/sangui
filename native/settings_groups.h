#ifndef SANGUI_SETTINGS_GROUPS_H
#define SANGUI_SETTINGS_GROUPS_H
#include <glib.h>
#include <stdbool.h>
#include <string.h>
/* Stable internal page IDs shared with the existing controls and CLI routing. */
enum { SG_PANEL=0, SG_THEMES, SG_LEGACY, SG_LANGUAGE, SG_TRAY, SG_PLUGINS,
 SG_TRANSPARENCY, SG_WALLPAPER, SG_LOCK, SG_SCREENSHOT, SG_PROFILE, SG_DISPLAYS,
 SG_STYLE, SG_PANEL_BEHAVIOR, SG_LAUNCHER, SG_SERVICES, SG_PLACES, SG_VIDEO, SG_ICONS, SG_UPDATES, SG_APP_ICONS, SG_NOTIFICATIONS };
enum { SG_PROFILE_GROUP, SG_APPEARANCE_GROUP, SG_PANEL_GROUP, SG_LAUNCHER_GROUP,
 SG_TOOLS_GROUP, SG_SECURITY_GROUP };
struct sg_group {const char*name;int pages[6];};
static const struct sg_group sg_groups[]={
 {"Profile",{SG_PROFILE,-1}},
 {"Appearance",{SG_THEMES,SG_STYLE,SG_TRANSPARENCY,SG_WALLPAPER,SG_ICONS,SG_APP_ICONS}},
 {"Panel & Displays",{SG_PANEL,SG_PANEL_BEHAVIOR,SG_LANGUAGE,SG_TRAY,SG_DISPLAYS,-1}},
 {"Launcher",{SG_LAUNCHER,SG_PLACES,-1}},
 {"Tools & Services",{SG_SERVICES,SG_NOTIFICATIONS,SG_SCREENSHOT,SG_UPDATES,-1}},
 {"Security & Plugins",{SG_LOCK,SG_PLUGINS,-1}},
};
struct sg_page {int group;const char*title,*description,*short_title;};
static const struct sg_page sg_pages[]={
 [SG_PANEL]={SG_PANEL_GROUP,"Panel designer","Arrange widgets, zones and their individual properties","Designer"},
 [SG_THEMES]={SG_APPEARANCE_GROUP,"Themes","Choose your colors and their source","Themes"},
 [SG_LEGACY]={SG_APPEARANCE_GROUP,"General preferences","Compatibility view for existing settings","General"},
 [SG_LANGUAGE]={SG_PANEL_GROUP,"Keyboard language","Choose how layouts appear on your panel","Language"},
 [SG_TRAY]={SG_PANEL_GROUP,"System tray","Organize visible and hidden tray icons","Tray"},
 [SG_PLUGINS]={SG_SECURITY_GROUP,"Plugins & permissions","Manage installed local widgets and optional actions","Plugins"},
 [SG_TRANSPARENCY]={SG_APPEARANCE_GROUP,"Transparency","Adjust surface opacity","Transparency"},
 [SG_WALLPAPER]={SG_APPEARANCE_GROUP,"Wallpaper","Choose desktop backgrounds and adaptive colors","Wallpaper"},
 [SG_LOCK]={SG_SECURITY_GROUP,"Lock screen","Configure the optional native secure locker","Lock screen"},
 [SG_SCREENSHOT]={SG_TOOLS_GROUP,"Screenshots","Capture, annotate and export preferences","Screenshots"},
 [SG_PROFILE]={SG_PROFILE_GROUP,"Your profile","Optional local appearance. Never changes your login or authentication.","Profile"},
 [SG_DISPLAYS]={SG_PANEL_GROUP,"Displays","Choose which outputs host the panel","Displays"},
 [SG_STYLE]={SG_APPEARANCE_GROUP,"Visual style","Menu background and motion","Style"},
 [SG_PANEL_BEHAVIOR]={SG_PANEL_GROUP,"Panel behavior","Dock layout and interaction","Behavior"},
 [SG_LAUNCHER]={SG_LAUNCHER_GROUP,"Launcher","Start and Quick Run preferences","General"},
 [SG_SERVICES]={SG_TOOLS_GROUP,"System services","Enable local services only when needed","Services"},
 [SG_PLACES]={SG_LAUNCHER_GROUP,"Places","Manage the local shortcuts shown in Start","Places"},
 [SG_VIDEO]={SG_APPEARANCE_GROUP,"Video wallpapers","Optional per-output local video playback","Video"},
 [SG_UPDATES]={SG_TOOLS_GROUP,"Updates","Check official Sangui releases","Updates"},
 [SG_ICONS]={SG_APPEARANCE_GROUP,"Shell icons","Choose a semantic icon pack or customize each shell role","Shell icons"},
 [SG_APP_ICONS]={SG_APPEARANCE_GROUP,"Application icons","Use installed XDG icon themes for applications","App icons"},
 [SG_NOTIFICATIONS]={SG_TOOLS_GROUP,"Notification placement","Choose position and spacing for notifications","Notices"},
};
static inline int settings_group_count(void){return (int)G_N_ELEMENTS(sg_groups);}
static inline int settings_group_for_page(int page){return page>=0&&page<(int)G_N_ELEMENTS(sg_pages)?sg_pages[page].group:-1;}
static inline int settings_group_first_page(int group){return group>=0&&group<settings_group_count()?sg_groups[group].pages[0]:-1;}
static inline int settings_group_page_count(int group){if(group<0||group>=settings_group_count())return 0;int n=0;while(n<6&&sg_groups[group].pages[n]>=0)n++;return n;}
static inline int settings_group_page(int group,int index){return index>=0&&index<settings_group_page_count(group)?sg_groups[group].pages[index]:-1;}
struct sg_item{int page,row;const char*label,*keywords;};
/* Rows map to the real action/slot row, not a second copy of state. */
static const struct sg_item sg_items[]={
 {SG_PROFILE,0,"Display name","profile nickname name greeting"},
 {SG_PROFILE,1,"Avatar","profile local photo image"},
 {SG_PROFILE,2,"Lock greeting","profile welcome lockscreen"},
 {SG_THEMES,0,"Color source","theme wallpaper palette adaptive"},
 {SG_THEMES,-1,"Themes","color dark light theme"},
 {SG_STYLE,0,"Menu background","start image backdrop"},
 {SG_STYLE,1,"Animations","motion reduced motion accessibility"},
 {SG_STYLE,2,"Start animation","start opening slide fade"},
 {SG_STYLE,4,"Quick Run opening animation","runner opening fade"},
 {SG_STYLE,6,"Quick Run results animation","expand collapse"},
 {SG_STYLE,8,"Popup animation","tray context menu"},
 {SG_STYLE,10,"Hover animation","feedback"},
 {SG_STYLE,12,"Drag animation","reorder settle"},
 {SG_STYLE,14,"Folder animation","start folder expand"},
 {SG_STYLE,16,"Notification animation","toast slide"},
 {SG_STYLE,18,"Agent drawer animation","agent hub slide"},
 {SG_ICONS,-1,"Icon packs","semantic icons individual role overrides custom PNG glyph rail tile gear"},
 {SG_TRANSPARENCY,0,"Transparency preset","soft opaque alpha"},
 {SG_TRANSPARENCY,1,"Panel opacity","transparent"},
 {SG_TRANSPARENCY,2,"Start opacity","transparent menu"},
 {SG_TRANSPARENCY,3,"Quick Run opacity","transparent runner"},
 {SG_TRANSPARENCY,4,"Settings opacity","transparent window"},
 {SG_TRANSPARENCY,5,"Tray & menus opacity","transparent"},
 {SG_WALLPAPER,0,"Wallpaper","background image desktop"},
 {SG_WALLPAPER,1,"Manage desktop wallpaper","desktop output"},
 {SG_WALLPAPER,2,"Wallpaper color source","adaptive palette"},
 {SG_WALLPAPER,3,"Auto-export compositor theme","advanced colors"},
 {SG_WALLPAPER,4,"Export compositor theme now","advanced colors"},
 {SG_VIDEO,0,"Video wallpaper output","local background monitor display"},
 {SG_VIDEO,1,"Enable video wallpaper","video player"},
 {SG_VIDEO,2,"Video wallpaper file","local path"},
 {SG_VIDEO,3,"Video wallpaper poster","palette fallback image"},
 {SG_VIDEO,4,"Hardware decode","video wallpaper GPU"},
 {SG_VIDEO,5,"Retry video player","wallpaper error"},
 {SG_PANEL,-1,"Panel designer","widgets add remove reorder zones drag constructor"},
 {SG_PANEL,-1,"Widget properties","width minimum width gap alignment clock format controls OSD date"},
 {SG_PANEL_BEHAVIOR,0,"Panel labels","show icon text"},
 {SG_PANEL_BEHAVIOR,1,"App dock alignment","taskbar zone position"},
 {SG_PANEL_BEHAVIOR,2,"Panel padding","advanced width spacing"},
 {SG_PANEL_BEHAVIOR,3,"Widget gap","advanced spacing"},
 {SG_PANEL_BEHAVIOR,4,"Window preview delay","advanced taskbar hover thumbnail"},
 {SG_LANGUAGE,-1,"Keyboard layout display","language EN RU flag keyboard"},
 {SG_TRAY,0,"Manage tray icons","system status notifier visible hidden"},
 {SG_DISPLAYS,-1,"Panel displays","screen output monitor primary all"},
 {SG_LAUNCHER,0,"Quick Run position","runner search top bottom center"},
 {SG_LAUNCHER,2,"Start grid rows","home apps folders 3 4 rows"},
 {SG_LAUNCHER,1,"Google search","runner opt-in provider web"},
 {SG_PLACES,-1,"Start Places","shortcuts local directories home downloads documents reorder add"},
 {SG_SERVICES,3,"Clipboard history","RAM privacy pin capture copies"},
 {SG_SERVICES,2,"Notification daemon","notifications opt-in toast history"},
 {SG_SERVICES,0,"Device OSD","control center volume brightness on-screen display"},
 {SG_SERVICES,1,"File chooser","file folder browse system dialog portal native picker"},
 {SG_SCREENSHOT,0,"Include pointer cursor","screenshot capture"},
 {SG_SCREENSHOT,1,"After capture","screenshot editor direct save"},
 {SG_SCREENSHOT,2,"Copy direct captures","screenshot clipboard"},
 {SG_SCREENSHOT,3,"Save directory","screenshot path pictures export"},
 {SG_SCREENSHOT,4,"File format","screenshot PNG"},
 {SG_LOCK,0,"Lock screen clock","locker time"},
 {SG_LOCK,1,"Lock screen date","locker calendar"},
 {SG_LOCK,2,"Lock alignment","position"},
 {SG_LOCK,3,"Lock background","wallpaper solid"},
 {SG_LOCK,4,"Wallpaper dim","locker advanced opacity"},
 {SG_LOCK,5,"Wallpaper blur","locker advanced"},
 {SG_LOCK,6,"Lock motion","animations"},
 {SG_LOCK,7,"Lock motion duration","advanced timing"},
 {SG_LOCK,8,"Start lock action","PAM secure lock"},
 {SG_LOCK,9,"Keyboard on lock","keyboard language input"},
 {SG_PLUGINS,-1,"Local plugins","manager plugin permission optional actions native SDK"},
 {SG_UPDATES,-1,"Updates","release version check install package manager"},
 {SG_APP_ICONS,0,"Application icon theme","XDG Papirus Papirus-Dark Breeze Adwaita icon theme"},
 {SG_NOTIFICATIONS,0,"Notification bell position","clock left right"},
 {SG_NOTIFICATIONS,1,"Notification screen","monitor connector output"},
 {SG_NOTIFICATIONS,2,"Notification top margin","toast padding distance"},
 {SG_NOTIFICATIONS,3,"Notification right margin","toast padding distance"},
 {SG_WALLPAPER,6,"Active window border override","Hyprland export advanced color hex"},
 {SG_STYLE,20,"Theme color animation","palette transitions smooth duration"},
};
static inline int settings_search_page(int i){return i>=0&&i<(int)G_N_ELEMENTS(sg_items)?sg_items[i].page:-1;}
static inline int settings_search_row(int i){return i>=0&&i<(int)G_N_ELEMENTS(sg_items)?sg_items[i].row:-1;}
#endif
