#include "SpatialUI/Tensor/Accessibility.hpp"
#ifdef SPATIALUI_ATSPI
#include <gio/gio.h>
#include <atspi/atspi-constants.h>
#endif
#include <algorithm>
#include <array>
#include <limits>
#include <string>
#include <utility>
namespace spatialui::tensor {
std::vector<SemanticNode> semantics(Window& w){
 std::vector<SemanticNode> result;const Id focus=w.focused(),selected=w.selected();
 for(Id id:w.query({})){
  const auto& e=w.authored(id);auto role=Role(uint32_t(get(e,field::role)));
  if(role==Role::none&&get(e,field::action))role=Role::button;
  if(role==Role::none)continue;
  auto t=Text(get(e,field::caption));auto name=t?std::string(w.caption(t)):std::string{};
  if(name.empty()&&(role==Role::label||role==Role::panel))continue;
  if(name.empty())name=role==Role::slider?"Slider":"Control";
  result.push_back({id,role,std::move(name),get(e,field::enabled)!=0,get(e,field::opacity)>.005f,id==focus,id==selected,uint32_t(get(e,field::action))});
 }
 return result;
}
#ifdef SPATIALUI_ATSPI
namespace {
constexpr Id frameId=std::numeric_limits<Id>::max();
const char* accessible="org.a11y.atspi.Accessible";const char* action="org.a11y.atspi.Action";
const char* textIface="org.a11y.atspi.Text";
const char* app="org.a11y.atspi.Application";const char* component="org.a11y.atspi.Component";
const char* root="/org/a11y/atspi/accessible/root";const char* framePath="/org/a11y/atspi/accessible/window";
std::string path(Id id){return id==0?root:id==frameId?framePath:"/org/a11y/atspi/accessible/tensor"+std::to_string(id);}
const char* xml=R"XML(<node>
<interface name="org.a11y.atspi.Accessible">
<property name="Name" type="s" access="read"/><property name="Description" type="s" access="read"/>
<property name="Parent" type="(so)" access="read"/><property name="ChildCount" type="i" access="read"/>
<property name="Locale" type="s" access="read"/><property name="AccessibleId" type="s" access="read"/><property name="HelpText" type="s" access="read"/>
<method name="GetChildAtIndex"><arg type="i" direction="in"/><arg type="(so)" direction="out"/></method>
<method name="GetChildren"><arg type="a(so)" direction="out"/></method>
<method name="GetIndexInParent"><arg type="i" direction="out"/></method>
<method name="GetRole"><arg type="u" direction="out"/></method>
<method name="GetRoleName"><arg type="s" direction="out"/></method>
<method name="GetLocalizedRoleName"><arg type="s" direction="out"/></method>
<method name="GetState"><arg type="au" direction="out"/></method>
<method name="GetAttributes"><arg type="a{ss}" direction="out"/></method>
<method name="GetApplication"><arg type="(so)" direction="out"/></method>
<method name="GetInterfaces"><arg type="as" direction="out"/></method>
<method name="GetRelationSet"><arg type="a(ua(so))" direction="out"/></method></interface>
<interface name="org.a11y.atspi.Application">
<property name="ToolkitName" type="s" access="read"/><property name="Version" type="s" access="read"/>
<property name="AtspiVersion" type="s" access="read"/><property name="Id" type="i" access="readwrite"/>
<method name="GetLocale"><arg type="u" direction="in"/><arg type="s" direction="out"/></method></interface>
<interface name="org.a11y.atspi.Action"><property name="NActions" type="i" access="read"/>
<method name="GetName"><arg type="i" direction="in"/><arg type="s" direction="out"/></method>
<method name="GetLocalizedName"><arg type="i" direction="in"/><arg type="s" direction="out"/></method>
<method name="GetDescription"><arg type="i" direction="in"/><arg type="s" direction="out"/></method>
<method name="GetKeyBinding"><arg type="i" direction="in"/><arg type="s" direction="out"/></method>
<method name="GetActions"><arg type="a(sss)" direction="out"/></method>
<method name="DoAction"><arg type="i" direction="in"/><arg type="b" direction="out"/></method></interface>
<interface name="org.a11y.atspi.Text">
<property name="CharacterCount" type="i" access="read"/><property name="CaretOffset" type="i" access="read"/>
<method name="GetText"><arg type="i" direction="in"/><arg type="i" direction="in"/><arg type="s" direction="out"/></method>
<method name="GetNSelections"><arg type="i" direction="out"/></method>
<method name="GetSelection"><arg type="i" direction="in"/><arg type="i" direction="out"/><arg type="i" direction="out"/></method>
</interface>
<interface name="org.a11y.atspi.Component">
<method name="GrabFocus"><arg type="b" direction="out"/></method></interface>
</node>)XML";
std::pair<unsigned,const char*> roleOf(Role r){
 switch(r){
  case Role::label:return {ATSPI_ROLE_LABEL,"label"};
  case Role::slider:return {ATSPI_ROLE_SLIDER,"slider"};
  case Role::textField:return {ATSPI_ROLE_ENTRY,"entry"};
  case Role::button:return {ATSPI_ROLE_BUTTON,"push button"};
  case Role::list:return {ATSPI_ROLE_LIST,"list"};
  case Role::listItem:return {ATSPI_ROLE_LIST_ITEM,"list item"};
  case Role::tree:return {ATSPI_ROLE_TREE,"tree"};
  case Role::treeItem:return {ATSPI_ROLE_TREE_ITEM,"tree item"};
  case Role::menu:return {ATSPI_ROLE_MENU,"menu"};
  case Role::menuItem:return {ATSPI_ROLE_MENU_ITEM,"menu item"};
  case Role::dialog:return {ATSPI_ROLE_DIALOG,"dialog"};
  default:return {ATSPI_ROLE_PANEL,"panel"};
 }
}
}
struct Accessibility::Impl {
 Window& window;std::string title;
 GDBusConnection* conn=nullptr;GDBusNodeInfo* spec=nullptr;
 std::vector<guint> registrations;
 struct Object {Impl* self;Id id;};
 std::vector<std::unique_ptr<Object>> objects;
 std::string parentName="org.a11y.atspi.Registry",parentPath=root;
 bool embedded=false;int registryId=0;
 Id oldFocus=0;
 static void returned(GObject* object,GAsyncResult* res,gpointer state){
  auto* self=static_cast<Impl*>(state);GError* err=nullptr;
  GVariant* v=g_dbus_connection_call_finish(G_DBUS_CONNECTION(object),res,&err);
  if(v){
   const char* name;const char* obj;g_variant_get(v,"((&s&o))",&name,&obj);
   self->parentName=name;self->parentPath=obj;self->embedded=true;g_variant_unref(v);
  }
  if(err)g_error_free(err);
  self->pending=false;
 }
 bool pending=false;
 Impl(Window& w,std::string t):window(w),title(std::move(t)){}
 ~Impl(){
  if(conn){
   if(pending){while(pending)g_main_context_iteration(nullptr,TRUE);}
   if(embedded)g_dbus_connection_call(conn,"org.a11y.atspi.Registry",root,"org.a11y.atspi.Socket","Unembed",
    g_variant_new("((so))",name(),root),nullptr,G_DBUS_CALL_FLAGS_NONE,400,nullptr,nullptr,nullptr);
   for(auto index:registrations)g_dbus_connection_unregister_object(conn,index);
   g_dbus_connection_flush_sync(conn,nullptr,nullptr);g_object_unref(conn);
  }
  if(spec)g_dbus_node_info_unref(spec);
 }
 const char* name()const{return conn?g_dbus_connection_get_unique_name(conn):"";}
 GVariant* ref(Id id)const{return g_variant_new("(so)",name(),path(id).c_str());}
 static GVariant* prop(GDBusConnection*,const gchar*,const gchar*,const gchar*,const gchar* key,GError**,gpointer ptr){
  auto o=*static_cast<Object*>(ptr);auto& self=*o.self;std::string_view p(key);
  auto all=semantics(self.window);auto it=std::find_if(all.begin(),all.end(),[&](const auto& q){return q.id==o.id;});
  if(p=="Id")return g_variant_new_int32(self.registryId);
  if(p=="ToolkitName")return g_variant_new_string("SpatialUI");
  if(p=="Version")return g_variant_new_string("0.8");
  if(p=="AtspiVersion")return g_variant_new_string("2.1");
  if(p=="Name")return g_variant_new_string(o.id==0||o.id==frameId?self.title.c_str():it!=all.end()?it->name.c_str():"");
  if(p=="Description"||p=="HelpText")return g_variant_new_string("");
  if(p=="Locale")return g_variant_new_string("C.UTF-8");
  if(p=="AccessibleId")return g_variant_new_string(path(o.id).c_str());
  if(p=="Parent"){if(o.id==0)return g_variant_new("(so)",self.parentName.c_str(),self.parentPath.c_str());return self.ref(o.id==frameId?0:frameId);}
  if(p=="ChildCount")return g_variant_new_int32(o.id==0?1:o.id==frameId?int(all.size()):0);
  if(p=="CharacterCount"&&it!=all.end())return g_variant_new_int32(int(g_utf8_strlen(it->name.c_str(),-1)));
  if(p=="CaretOffset"&&it!=all.end()){
   const auto edit=self.window.editState();
   return g_variant_new_int32(edit.tensor==o.id?int(g_utf8_pointer_to_offset(it->name.c_str(),it->name.c_str()+edit.caret)):0);
  }
  if(p=="NActions")return g_variant_new_int32(it!=all.end()&&it->action?1:0);
  return nullptr;
 }
 static gboolean assign(GDBusConnection*,const gchar*,const gchar*,const gchar*,const gchar* key,GVariant* v,GError**,gpointer ptr){
  if(std::string_view(key)!="Id")return FALSE;
  static_cast<Object*>(ptr)->self->registryId=g_variant_get_int32(v);return TRUE;
 }
 static void method(GDBusConnection*,const gchar*,const gchar*,const gchar*,const gchar* m,GVariant* args,GDBusMethodInvocation* inv,gpointer ptr){
  auto o=*static_cast<Object*>(ptr);auto& self=*o.self;std::string_view cmd=m;
  auto all=semantics(self.window);auto it=std::find_if(all.begin(),all.end(),[&](const auto& n){return n.id==o.id;});
  bool element=it!=all.end(),activates=element&&it->action;
  const auto role=o.id==0?std::pair<unsigned,const char*>{ATSPI_ROLE_APPLICATION,"application"}:
      o.id==frameId?std::pair<unsigned,const char*>{ATSPI_ROLE_FRAME,"frame"}:roleOf(element?it->role:Role::none);
  auto send=[&](GVariant* answer){g_dbus_method_invocation_return_value(inv,answer);};
  if(cmd=="GetRole")send(g_variant_new("(u)",role.first));
  else if(cmd=="GetRoleName"||cmd=="GetLocalizedRoleName")send(g_variant_new("(s)",role.second));
  else if(cmd=="GetLocale")send(g_variant_new("(s)","C.UTF-8"));
  else if(cmd=="GetApplication")send(g_variant_new("(@(so))",self.ref(0)));
  else if(cmd=="GetIndexInParent")send(g_variant_new("(i)",o.id==frameId?0:element?int(it-all.begin()):-1));
  else if(cmd=="GetChildAtIndex"){
   int i=-1;g_variant_get(args,"(i)",&i);
   if(o.id==0&&i==0)send(g_variant_new("(@(so))",self.ref(frameId)));
   else if(o.id==frameId&&i>=0&&i<int(all.size()))send(g_variant_new("(@(so))",self.ref(all[std::size_t(i)].id)));
   else send(g_variant_new("((so))","","/org/a11y/atspi/null"));
  }else if(cmd=="GetChildren"){
   GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a(so)"));
   if(o.id==0)g_variant_builder_add_value(&b,self.ref(frameId));
   if(o.id==frameId)for(auto& n:all)g_variant_builder_add_value(&b,self.ref(n.id));
   send(g_variant_new("(a(so))",&b));
  }else if(cmd=="GetInterfaces"){
   GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("as"));g_variant_builder_add(&b,"s",accessible);
   if(o.id==0)g_variant_builder_add(&b,"s",app);
   if(element){g_variant_builder_add(&b,"s",component);if(activates)g_variant_builder_add(&b,"s",action);if(it->role==Role::textField)g_variant_builder_add(&b,"s",textIface);}
   send(g_variant_new("(as)",&b));
  }else if(cmd=="GetState"){
   std::array<uint32_t,2> state{};
   auto put=[&](unsigned bit){state[bit/32]|=uint32_t(1)<<(bit%32);};
   if(!element||it->shown){put(ATSPI_STATE_VISIBLE);put(ATSPI_STATE_SHOWING);}
   if(!element||it->enabled){put(ATSPI_STATE_ENABLED);put(ATSPI_STATE_SENSITIVE);}
   if(activates)put(ATSPI_STATE_FOCUSABLE);
   if(element&&it->focused)put(ATSPI_STATE_FOCUSED);
   if(element&&it->selected)put(ATSPI_STATE_SELECTED);
   if(element&&it->role==Role::textField){put(ATSPI_STATE_EDITABLE);put(ATSPI_STATE_SINGLE_LINE);}
   auto array=g_variant_new_fixed_array(G_VARIANT_TYPE_UINT32,state.data(),2,sizeof(uint32_t));send(g_variant_new("(@au)",array));
  }else if(cmd=="GetAttributes"||cmd=="GetRelationSet"){
   bool attributes=cmd=="GetAttributes";GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE(attributes?"a{ss}":"a(ua(so))"));
   send(g_variant_new(attributes?"(a{ss})":"(a(ua(so)))",&b));
  }else if(cmd=="GetText"&&element){
   gint begin=0,end=0;g_variant_get(args,"(ii)",&begin,&end);
   const char* str=it->name.c_str();const int n=int(g_utf8_strlen(str,-1));
   begin=std::clamp(begin,0,n);end=end<0?n:std::clamp(end,begin,n);
   const auto* first=g_utf8_offset_to_pointer(str,begin);const auto* last=g_utf8_offset_to_pointer(str,end);
   const std::string value(first,last);send(g_variant_new("(s)",value.c_str()));
  }else if(cmd=="GetNSelections"||cmd=="GetSelection"){
   const auto edit=self.window.editState();bool has=element&&edit.tensor==o.id&&edit.caret!=edit.anchor;
   if(cmd=="GetNSelections")send(g_variant_new("(i)",has?1:0));
   else{
    gint selection=-1;g_variant_get(args,"(i)",&selection);
    if(!has||selection!=0)send(g_variant_new("(ii)",-1,-1));
    else{
     const char* str=it->name.c_str();
     const int start=int(g_utf8_pointer_to_offset(str,str+std::min(edit.caret,edit.anchor)));
     const int end=int(g_utf8_pointer_to_offset(str,str+std::max(edit.caret,edit.anchor)));
     send(g_variant_new("(ii)",start,end));
    }
   }
  }else if(cmd=="GrabFocus")send(g_variant_new("(b)",activates&&self.window.requestFocus(o.id)));
  else if(cmd=="DoAction"){
   int i=-1;g_variant_get(args,"(i)",&i);send(g_variant_new("(b)",i==0&&activates&&self.window.requestAction(o.id)));
  }else if(cmd=="GetActions"){
   GVariantBuilder b;g_variant_builder_init(&b,G_VARIANT_TYPE("a(sss)"));
   if(activates)g_variant_builder_add(&b,"(sss)","activate","Activate this tensor","");send(g_variant_new("(a(sss))",&b));
  }else if(cmd=="GetName"||cmd=="GetLocalizedName"||cmd=="GetDescription"||cmd=="GetKeyBinding"){
   int i=-1;g_variant_get(args,"(i)",&i);
   send(g_variant_new("(s)",i!=0||!activates||cmd=="GetKeyBinding"?"":cmd=="GetDescription"?"Activate this tensor":"activate"));
  }else g_dbus_method_invocation_return_dbus_error(inv,"org.a11y.atspi.Error.NotSupported","Method not available");
 }
 void add(Id id,bool activates,bool text=false){
  objects.push_back(std::make_unique<Object>(Object{this,id}));
  static const GDBusInterfaceVTable table{method,prop,assign,{nullptr}};
  auto object=path(id);
  for(auto iface:{accessible,id==0?app:nullptr,id&&id!=frameId?component:nullptr,activates?action:nullptr,text?textIface:nullptr}){
   if(!iface)continue;auto* details=g_dbus_node_info_lookup_interface(spec,iface);
   if(auto n=g_dbus_connection_register_object(conn,object.c_str(),details,&table,objects.back().get(),nullptr,nullptr))registrations.push_back(n);
  }
 }
 void init(){
  GError* err=nullptr;std::string endpoint;
  if(const char* preset=g_getenv("AT_SPI_BUS_ADDRESS"))endpoint=preset;
  if(endpoint.empty()){
   GDBusConnection* session=g_bus_get_sync(G_BUS_TYPE_SESSION,nullptr,&err);
   if(!session){if(err)g_error_free(err);return;}
   GVariant* reply=g_dbus_connection_call_sync(session,"org.a11y.Bus","/org/a11y/bus","org.a11y.Bus","GetAddress",nullptr,G_VARIANT_TYPE("(s)"),G_DBUS_CALL_FLAGS_NONE,1400,nullptr,&err);
   g_object_unref(session);if(!reply){if(err)g_error_free(err);return;}
   const char* address=nullptr;g_variant_get(reply,"(&s)",&address);endpoint=address;
   g_variant_unref(reply);
  }
  conn=g_dbus_connection_new_for_address_sync(endpoint.c_str(),GDBusConnectionFlags(G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT|G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION),nullptr,nullptr,&err);
  if(!conn){if(err)g_error_free(err);return;}
  spec=g_dbus_node_info_new_for_xml(xml,nullptr);if(!spec)return;
  add(0,false);add(frameId,false);
  for(auto& node:semantics(window))add(node.id,node.action!=0,node.role==Role::textField);
  pending=true;
  g_dbus_connection_call(conn,"org.a11y.atspi.Registry",root,"org.a11y.atspi.Socket","Embed",g_variant_new("((so))",name(),root),
   G_VARIANT_TYPE("((so))"),G_DBUS_CALL_FLAGS_NONE,1600,nullptr,returned,this);
 }
 void pump(){
  for(int i=0;i<20&&g_main_context_pending(nullptr);i++)g_main_context_iteration(nullptr,FALSE);
  if(!embedded)return;const auto focus=window.focused();
  if(focus!=oldFocus){
   for(auto id:{oldFocus,focus})if(id)g_dbus_connection_emit_signal(conn,nullptr,path(id).c_str(),"org.a11y.atspi.Event.Object","StateChanged",
      g_variant_new("(siiva{sv})","focused",int(id==focus),0,g_variant_new_int32(0),nullptr),nullptr);
   oldFocus=focus;
  }
 }
};
Accessibility::Accessibility(Window& w,std::string name):p_(std::make_unique<Impl>(w,std::move(name))){p_->init();}
Accessibility::~Accessibility()=default;
void Accessibility::pump(){p_->pump();}
bool Accessibility::connected()const{return p_->embedded;}
std::string Accessibility::busName()const{return p_->name()?p_->name():"";}
#else
// The semantic tree is portable; the AT-SPI transport is Linux-only.
struct Accessibility::Impl {};
Accessibility::Accessibility(Window&,std::string):p_(std::make_unique<Impl>()){}
Accessibility::~Accessibility()=default;
void Accessibility::pump(){}
bool Accessibility::connected()const{return false;}
std::string Accessibility::busName()const{return {};}
#endif
}
