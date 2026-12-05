#include "Ime.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <utility>
#include <vector>

namespace spatialui::tensor {
struct Ime::Impl {
 glass::Runtime& runtime;
 GtkIMContext* ctx=nullptr;
 GdkWindow* window=nullptr;
 bool focused=false;
 std::vector<std::pair<bool,std::string>> pending;
 explicit Impl(glass::Runtime& r):runtime(r){}
 ~Impl(){
  runtime.textKeyFilter({});
  if(ctx)g_object_unref(ctx);
  if(window)g_object_unref(window);
 }
 void push(bool committed,const char* text){
  if(pending.size()<48)pending.emplace_back(committed,text?text:"");
 }
 void init(){
  const auto xid=runtime.x11Window();
  if(!xid||!gtk_init_check(nullptr,nullptr))return;
  auto* display=gdk_display_get_default();
  if(!display||!GDK_IS_X11_DISPLAY(display))return;
  window=gdk_x11_window_foreign_new_for_display(display,xid);
  if(!window)return;
  ctx=gtk_im_multicontext_new();gtk_im_context_set_client_window(ctx,window);
  gtk_im_context_set_use_preedit(ctx,TRUE);
  GdkRectangle candidate={16,16,1,24};gtk_im_context_set_cursor_location(ctx,&candidate);
  g_signal_connect(ctx,"preedit-changed",G_CALLBACK(+[](GtkIMContext* context,gpointer data){
   char* c=nullptr;gtk_im_context_get_preedit_string(context,&c,nullptr,nullptr);
   static_cast<Impl*>(data)->push(false,c);g_free(c);
  }),this);
  g_signal_connect(ctx,"commit",G_CALLBACK(+[](GtkIMContext*,const char* c,gpointer data){
   static_cast<Impl*>(data)->push(true,c);
  }),this);
  runtime.textKeyFilter([this](int scan,int action,int mods){return filter(scan,action,mods);});
 }
 bool filter(int scancode,int action,int mods){
  if(!ctx||!focused||scancode<=0||scancode>65535)return false;
  GdkModifierType state=GdkModifierType((mods&GLFW_MOD_SHIFT?GDK_SHIFT_MASK:0)|
              (mods&GLFW_MOD_CONTROL?GDK_CONTROL_MASK:0)|(mods&GLFW_MOD_ALT?GDK_MOD1_MASK:0)|
              (mods&GLFW_MOD_SUPER?GDK_SUPER_MASK:0));
  const auto* unused=window;(void)unused;
  auto* display=gdk_window_get_display(window);auto* map=gdk_keymap_get_for_display(display);
  guint key=0;gint group=0,level=0;GdkModifierType consumed{};
  if(!gdk_keymap_translate_keyboard_state(map,guint(scancode),state,0,&key,&group,&level,&consumed))return false;
  GdkEvent* event=gdk_event_new(action==GLFW_RELEASE?GDK_KEY_RELEASE:GDK_KEY_PRESS);
  auto& e=event->key;e.window=GDK_WINDOW(g_object_ref(window));e.send_event=TRUE;
  e.time=GDK_CURRENT_TIME;e.state=state;e.keyval=key;e.hardware_keycode=guint16(scancode);e.group=guint8(group);
  auto* seat=gdk_display_get_default_seat(display);
  if(seat)gdk_event_set_device(event,gdk_seat_get_keyboard(seat));
  const bool used=gtk_im_context_filter_keypress(ctx,&e);
  gdk_event_free(event);return used;
 }
};
Ime::Ime(glass::Runtime& r):p_(std::make_unique<Impl>(r)){p_->init();}
Ime::~Ime()=default;
bool Ime::active()const{return p_->ctx!=nullptr;}
void Ime::focus(bool a){
 if(!p_->ctx||p_->focused==a)return;
 p_->focused=a;
 if(a)gtk_im_context_focus_in(p_->ctx);
 else {gtk_im_context_reset(p_->ctx);gtk_im_context_focus_out(p_->ctx);p_->pending.clear();}
}
void Ime::pump(){if(p_->ctx)for(int i=0;i<12&&g_main_context_pending(nullptr);i++)g_main_context_iteration(nullptr,FALSE);}
std::vector<std::pair<bool,std::string>> Ime::take(){return std::exchange(p_->pending,{});}
}
