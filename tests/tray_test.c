#include "../native/tray.c"
#include <assert.h>
#include <glib/gstdio.h>
int main(void){
 char*temp_root=g_dir_make_tmp("sangui-tray-XXXXXX",NULL);assert(temp_root);g_setenv("XDG_CONFIG_HOME",temp_root,TRUE);cfg_load();
 GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a(iiay)"));
 const guint8 bytes[]={255,255,0,0,128,0,255,0};
 GVariant*a=g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE,bytes,8,1);
 g_variant_builder_add(&b,"(ii@ay)",2,1,a);
 GVariant*v=g_variant_ref_sink(g_variant_builder_end(&b));cairo_surface_t*s=pixmap(v);assert(s);
 cairo_surface_flush(s);uint32_t*p=(uint32_t*)cairo_image_surface_get_data(s);
 assert(p[0]==0xffff0000 && p[1]==0x80008000);
 cairo_surface_destroy(s);g_variant_unref(v);
 GDBusNodeInfo*protocol=g_dbus_node_info_new_for_xml(xml,NULL);assert(protocol&&protocol->interfaces[0]&&protocol->interfaces[1]&&!strcmp(protocol->interfaces[1]->name,WATCH_FDO));g_dbus_node_info_unref(protocol);
 char*service=NULL,*object=NULL;
 assert(split_registration(":1.23","/StatusNotifierItem",&service,&object)&&!strcmp(service,":1.23")&&!strcmp(object,"/StatusNotifierItem"));g_free(service);g_free(object);
 assert(split_registration(NULL,"org.freedesktop.StatusNotifierItem-12-1@/StatusNotifierItem",&service,&object)&&!strcmp(service,"org.freedesktop.StatusNotifierItem-12-1"));g_free(service);g_free(object);
 assert(!split_registration(NULL,"/StatusNotifierItem",&service,&object));
 assert(!registration_owned(":1.1",":1.2")&&registration_owned(":1.1",":1.1"));
 add(":1.23","/StatusNotifierItem");assert(count==1&&tray_count()==1);
 add(":1.23","/StatusNotifierItem");assert(count==1);
 add(NULL,"org.example.App/StatusNotifierItem");assert(count==2);
 items[0].stable=g_strdup("telegram");items[1].stable=g_strdup("discord");
 uint64_t token=tray_token(0,0);assert(token&&tray_token_index(0,token)==0);
 assert(tray_move(0,0,1,0)==0 && tray_count()==1 && tray_group_count(1)==1);
 assert(!strcmp(items[group_index(1,0)].stable,"telegram"));assert(tray_token_index(1,token)==0&&tray_token_index(0,token)==-1);
 cfg_close();cfg_load();assert(tray_group_count(1)==1);
 assert(tray_move(1,0,0,0)==0 && tray_group_count(1)==0 && tray_count()==2);
 assert(!strcmp(items[group_index(0,0)].stable,"telegram"));
 GVariant*r=g_variant_ref_sink(registered());assert(g_variant_n_children(r)==2);g_variant_unref(r);
 r=g_variant_ref_sink(registered_for(1));assert(g_variant_n_children(r)==2);GVariant*elem=g_variant_get_child_value(r,0);assert(!strcmp(g_variant_get_string(elem,NULL),":1.23"));g_variant_unref(elem);g_variant_unref(r);
 g_free(items[1].status);items[1].status=g_strdup("Passive");assert(tray_count()==1);
 remove_at(0);assert(count==1&&tray_count()==0&&tray_group_count(1)==1);
 assert(tray_move(1,0,0,0)==0&&tray_count()==1); // explicit pin overrides Passive
 struct item discord={.service=g_strdup(":1.42"),.path=g_strdup("/StatusNotifierItem"),.owner=g_strdup(":1.42"),.app_name=g_strdup("Discord")};
 GVariantBuilder discord_props,pix;g_variant_builder_init(&discord_props,G_VARIANT_TYPE("a{sv}"));g_variant_builder_init(&pix,G_VARIANT_TYPE("a(iiay)"));
 g_variant_builder_add(&discord_props,"{sv}","Id",g_variant_new_string("_status"));
 g_variant_builder_add(&discord_props,"{sv}","Title",g_variant_new_string(""));
 g_variant_builder_add(&discord_props,"{sv}","ToolTip",g_variant_new("(s@a(iiay)ss)","",g_variant_builder_end(&pix),"Discord",""));
 g_variant_builder_add(&discord_props,"{sv}","Status",g_variant_new_string("Active"));
 GVariant*dict=g_variant_ref_sink(g_variant_builder_end(&discord_props));apply_properties(&discord,dict);assert(!strcmp(discord.title,"Discord")&&!strcmp(discord.stable,"app:discord"));g_variant_unref(dict);
 discord.alias=g_strdup("org.example.Mutable");assert(!strcmp(item_destination(&discord),"org.example.Mutable")&&!strcmp(item_action_destination(&discord),":1.42"));struct item unverified={.service="org.example.Mutable",.owner="org.example.Mutable"};assert(!item_action_destination(&unverified));unverified.owner=NULL;assert(!item_action_destination(&unverified));
 assert(item_sender(&discord,":1.42","/StatusNotifierItem")&&!item_sender(&discord,":1.24","/StatusNotifierItem"));
 assert(human_label("_status")==NULL&&human_label("chrome_status_icon_1")==NULL);
 g_variant_builder_init(&discord_props,G_VARIANT_TYPE("a{sv}"));g_variant_builder_add(&discord_props,"{sv}","Id",g_variant_new_string("_status"));dict=g_variant_ref_sink(g_variant_builder_end(&discord_props));apply_properties(&discord,dict);assert(!strcmp(discord.title,"Discord"));g_variant_unref(dict);release_item(&discord);
 char*theme=g_build_filename(temp_root,"hicolor","22x22","apps",NULL);assert(g_mkdir_with_parents(theme,0700)==0);char*icon=g_build_filename(theme,"discord.png",NULL);assert(g_file_set_contents(icon,"fixture",7,NULL));
 char*resolved=resolve_item_icon("discord",temp_root);assert(resolved&&!strcmp(resolved,icon));g_free(resolved);assert(!resolve_item_icon("../private",temp_root));g_remove(icon);g_rmdir(theme);char*parent=g_path_get_dirname(theme);g_rmdir(parent);char*parent2=g_path_get_dirname(parent);g_rmdir(parent2);g_free(parent);g_free(parent2);g_free(theme);g_free(icon);
 GVariantBuilder props,kids,childprops,emptykids;
 g_variant_builder_init(&props,G_VARIANT_TYPE("a{sv}"));
 g_variant_builder_init(&kids,G_VARIANT_TYPE("av"));
 g_variant_builder_init(&childprops,G_VARIANT_TYPE("a{sv}"));
 g_variant_builder_add(&childprops,"{sv}","label",g_variant_new_string("_Open"));
 g_variant_builder_add(&childprops,"{sv}","children-display",g_variant_new_string("submenu"));
 g_variant_builder_init(&emptykids,G_VARIANT_TYPE("av"));
 g_variant_builder_add(&kids,"v",g_variant_new("(ia{sv}av)",11,&childprops,&emptykids));
 GVariant*root=g_variant_ref_sink(g_variant_new("(ia{sv}av)",0,&props,&kids));
 parse_menu(root);assert(tray_menu_count()==1 && !strcmp(tray_menu_label(0),"Open") && tray_menu_enabled(0) && tray_menu_submenu(0));
 g_variant_unref(root);menu_service=g_strdup(":1.42");menu_path=g_strdup("/Menu");menu_item_token=items[0].token;uint64_t menu_rev=tray_menu_generation();
 menu_updated(NULL,":1.99","/Menu",MENU_IFACE,"LayoutUpdated",NULL,NULL);menu_updated(NULL,":1.42","/Other",MENU_IFACE,"ItemsPropertiesUpdated",NULL,NULL);assert(tray_menu_generation()==menu_rev&&tray_menu_count()==1);
 menu_updated(NULL,":1.42","/Menu",MENU_IFACE,"LayoutUpdated",NULL,NULL);assert(tray_menu_generation()!=menu_rev&&!tray_menu_count()&&!menu_item_token&&!menu_service);
 tray_menu_preview();menu_service=g_strdup(":1.42");menu_path=g_strdup("/Menu");menu_item_token=items[0].token;menu_rev=tray_menu_generation();remove_at(0);assert(tray_menu_generation()!=menu_rev&&!tray_menu_count()&&!menu_item_token);
 tray_close();cfg_close();char*dir=g_build_filename(temp_root,"sangui",NULL),*path=g_build_filename(dir,"config.ini",NULL);g_remove(path);g_rmdir(dir);g_rmdir(temp_root);g_free(path);g_free(dir);g_free(temp_root);
 puts("PASS: SNI item registration/dedup/visibility/removal and ARGB pixmap decoding and DBusMenu layout parsing");
}
