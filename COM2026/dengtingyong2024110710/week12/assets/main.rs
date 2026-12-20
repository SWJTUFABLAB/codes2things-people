#![cfg_attr(target_os="windows", windows_subsystem="windows")]
use eframe::egui;
use egui::{Color32 as C, Vec2, RichText};
use serde::{Serialize,Deserialize};
use std::time::{Instant,Duration};
#[derive(Serialize,Deserialize)]
#[serde(default)]
struct Pet { name:String, mood:u32, food:u32, xp:u32, auto:bool, birthday_month:u32, birthday_day:u32, birthday_seen:String, chibi:bool }
impl Default for Pet { fn default()->Self {Self{name:"小灰".into(),mood:90,food:85,xp:0,auto:true,birthday_month:0,birthday_day:0,birthday_seen:String::new(),chibi:false}} }
#[derive(Clone,Copy,PartialEq,Debug)]
enum Action { Idle, Blink, Wave, Jump, Heart, Shy, Angry, Surprise, Curious, Sit, Read, Drink, Eat, Cat, Sleep, Stretch, Walk, Birthday }
impl Action {
 const ALL:[Self;18]=[Self::Idle,Self::Blink,Self::Wave,Self::Jump,Self::Heart,Self::Shy,Self::Angry,Self::Surprise,Self::Curious,Self::Sit,Self::Read,Self::Drink,Self::Eat,Self::Cat,Self::Sleep,Self::Stretch,Self::Walk,Self::Birthday];
 fn duration(self)->f32 {match self{Self::Idle=>0.,Self::Sleep=>15.,Self::Read=>10.,Self::Walk=>5.,Self::Sit|Self::Cat=>6.,Self::Birthday=>8.,Self::Blink=>0.6,_=>2.5}}
 fn label(self)->&'static str { ["站立","眨眼","挥手","跳跃","比心","害羞","生气","惊讶","疑惑","发呆","看书","喝奶茶","吃零食","抱猫","睡觉","伸懒腰","散步","生日祝福"][self as usize] }
 fn expression(self)->&'static str {match self {Self::Jump|Self::Wave|Self::Heart|Self::Birthday|Self::Eat|Self::Drink|Self::Cat=>"开心",Self::Shy=>"害羞",Self::Angry=>"生气",Self::Surprise=>"惊讶",Self::Curious=>"疑惑",Self::Sleep|Self::Stretch=>"困倦",Self::Sit=>"委屈",_=>"微笑"}}
}
struct App {pet:Pet,path:std::path::PathBuf,locked:bool,err:String,tex:Vec<egui::TextureHandle>,action:Action,started:Instant,last:Instant,tick:Instant,created:Instant,panel:bool,msg:String,clicks:u32,pending:Option<Instant>,press:Option<Instant>,held:bool,minutes:u64,timer:Option<Instant>,water:bool,next_water:Instant, click_zone:u8, hover_since:Option<Instant>, hover_done:bool, rng:u64, walk_dir:f32, walk_tick:Instant, date_tick:Instant}
impl App {
 fn new(cc:&eframe::CreationContext<'_>)->Self {chinese(&cc.egui_ctx);let path=data_path("MiaoPet","pet_v2.json");let (pet,locked,err)=match std::fs::read(&path){Ok(b)=>match serde_json::from_slice(&b){Ok(p)=>(p,false,String::new()),Err(e)=>(Pet::default(),true,e.to_string())},Err(e) if e.kind()==std::io::ErrorKind::NotFound=>(Pet::default(),false,String::new()),Err(e)=>(Pet::default(),true,e.to_string())};let tex=[include_bytes!("../assets/pose_idle.png").as_slice(),include_bytes!("../assets/pose_blink.png").as_slice(),include_bytes!("../assets/pose_wave.png").as_slice(),include_bytes!("../assets/pose_jump.png").as_slice(),include_bytes!("../assets/pose_heart.png").as_slice(),include_bytes!("../assets/pose_shy.png").as_slice(),include_bytes!("../assets/pose_angry.png").as_slice(),include_bytes!("../assets/pose_surprise.png").as_slice(),include_bytes!("../assets/pose_curious.png").as_slice(),include_bytes!("../assets/pose_sit.png").as_slice(),include_bytes!("../assets/pose_read.png").as_slice(),include_bytes!("../assets/pose_drink.png").as_slice(),include_bytes!("../assets/pose_eat.png").as_slice(),include_bytes!("../assets/pose_cat.png").as_slice(),include_bytes!("../assets/pose_sleep.png").as_slice(),include_bytes!("../assets/pose_stretch.png").as_slice(),include_bytes!("../assets/pose_walk.png").as_slice(),include_bytes!("../assets/pose_birthday.png").as_slice(),include_bytes!("../assets/wave_0.png").as_slice(),include_bytes!("../assets/wave_1.png").as_slice(),include_bytes!("../assets/wave_2.png").as_slice(),include_bytes!("../assets/wave_3.png").as_slice(),include_bytes!("../assets/jump_0.png").as_slice(),include_bytes!("../assets/jump_1.png").as_slice(),include_bytes!("../assets/jump_2.png").as_slice(),include_bytes!("../assets/jump_3.png").as_slice(),include_bytes!("../assets/jump_4.png").as_slice(),include_bytes!("../assets/jump_5.png").as_slice(),include_bytes!("../assets/heart_0.png").as_slice(),include_bytes!("../assets/heart_1.png").as_slice(),include_bytes!("../assets/heart_2.png").as_slice(),include_bytes!("../assets/heart_3.png").as_slice(),include_bytes!("../assets/angry_0.png").as_slice(),include_bytes!("../assets/angry_1.png").as_slice(),include_bytes!("../assets/angry_2.png").as_slice(),include_bytes!("../assets/angry_3.png").as_slice(),include_bytes!("../assets/angry_4.png").as_slice(),include_bytes!("../assets/angry_5.png").as_slice(),include_bytes!("../assets/walk_0.png").as_slice(),include_bytes!("../assets/walk_1.png").as_slice(),include_bytes!("../assets/walk_2.png").as_slice(),include_bytes!("../assets/walk_3.png").as_slice(),include_bytes!("../assets/walk_4.png").as_slice(),include_bytes!("../assets/walk_5.png").as_slice(),include_bytes!("../assets/walk_6.png").as_slice(),include_bytes!("../assets/walk_7.png").as_slice(),include_bytes!("../assets/sleep_0.png").as_slice(),include_bytes!("../assets/sleep_1.png").as_slice(),include_bytes!("../assets/sleep_2.png").as_slice(),include_bytes!("../assets/sleep_3.png").as_slice()].iter().enumerate().map(|(i,b)|{let im=image::load_from_memory(b).expect("embedded sprite").to_rgba8();let size=[im.width() as usize,im.height() as usize];cc.egui_ctx.load_texture(format!("pet{i}"),egui::ColorImage::from_rgba_unmultiplied(size,im.as_raw()),egui::TextureOptions::LINEAR)}).collect();let n=Instant::now();Self{pet,path,locked,err,tex,action:Action::Idle,started:n,last:n,tick:n,created:n,panel:false,msg:"今天也要开心呀！".into(),clicks:0,pending:None,press:None,held:false,minutes:25,timer:None,water:false,next_water:n+Duration::from_secs(3600),click_zone:0,hover_since:None,hover_done:false,rng:0x71a5c3,walk_dir:1.,walk_tick:n,date_tick:n-Duration::from_secs(60)}}
 fn save(&mut self){if !self.locked{self.err=save_json(&self.path,&self.pet).err().unwrap_or_default();}}
 fn act(&mut self,a:Action){self.action=a;self.started=Instant::now();self.last=self.started;self.msg=match a{Action::Idle=>"陪你一起度过今天",Action::Wave=>"嗨！你来啦！",Action::Jump=>"好开心！",Action::Surprise=>"咦？怎么啦？",Action::Heart=>"送你一颗小心心！",Action::Angry=>"别一直戳我啦！",Action::Sleep=>"呼……晚安",Action::Read=>"一起认真学习吧！",Action::Eat=>"补充能量！",Action::Walk=>"出去散散步～",Action::Blink=>"眨眨眼～",Action::Shy=>"哎呀，有点害羞！",Action::Curious=>"你在做什么呀？",Action::Sit=>"陪我坐一会儿嘛",Action::Drink=>"奶茶真好喝！",Action::Cat=>"小猫也来陪你啦",Action::Stretch=>"伸个懒腰！",Action::Birthday=>"生日快乐！愿你天天开心！"}.into();}
 fn interact(&mut self,a:Action){self.pet.xp=self.pet.xp.saturating_add(2);self.pet.mood=if a==Action::Angry{self.pet.mood.saturating_sub(3)}else{self.pet.mood.saturating_add(2).min(100)};if a==Action::Eat{self.pet.food=self.pet.food.saturating_add(15).min(100);}self.act(a);self.save();}
 fn toggle(&mut self,ctx:&egui::Context){self.panel=!self.panel;ctx.send_viewport_cmd(egui::ViewportCommand::InnerSize(if self.panel{Vec2::new(330.,820.)}else{Vec2::new(270.,395.)}));}
}
impl eframe::App for App {
 fn clear_color(&self,_:&egui::Visuals)->[f32;4]{[0.,0.,0.,0.]}
 fn update(&mut self,ctx:&egui::Context,_:&mut eframe::Frame){
 ctx.request_repaint_after(Duration::from_millis(33));
 if self.tick.elapsed().as_secs()>=1800{self.tick=Instant::now();self.pet.food=self.pet.food.saturating_sub(2);self.save();}
 if self.timer.is_some_and(|t|Instant::now()>=t){self.timer=None;self.act(Action::Heart);self.msg="专注完成，休息一下吧！".into();}
 if self.water && Instant::now()>=self.next_water{self.next_water=Instant::now()+Duration::from_secs(3600);self.act(Action::Eat);self.msg="记得喝水！".into();}
 if self.pending.is_some_and(|t|t.elapsed().as_millis()>320){let a=match self.clicks{1=>match self.click_zone{1=>Action::Shy,2=>Action::Curious,3=>Action::Cat,_=>Action::Wave},2=>Action::Jump,_=>Action::Angry};self.clicks=0;self.pending=None;self.interact(a);}
 if self.action!=Action::Idle && self.started.elapsed().as_secs_f32()>self.action.duration(){let next=if self.action==Action::Sleep{Action::Stretch}else{Action::Idle};self.act(next);}
 if self.pet.auto && self.action==Action::Idle && self.last.elapsed().as_secs()>18{let seq=[Action::Blink,Action::Walk,Action::Read,Action::Sleep,Action::Sit,Action::Drink,Action::Eat,Action::Cat,Action::Curious,Action::Stretch];self.rng=self.rng.wrapping_mul(6364136223846793005).wrapping_add(1);self.act(seq[(self.rng>>32) as usize%seq.len()]);}
 if self.date_tick.elapsed().as_secs()>=30 {self.date_tick=Instant::now();use chrono::Datelike;let today=chrono::Local::now().date_naive();let key=today.to_string();if self.pet.birthday_month==today.month() && self.pet.birthday_day==today.day() && self.pet.birthday_seen!=key {self.pet.birthday_seen=key;self.act(Action::Birthday);self.save();}}
 if self.action==Action::Walk && !self.panel && self.walk_tick.elapsed().as_millis()>=45 {self.walk_tick=Instant::now();let info=ctx.input(|i|i.viewport().clone());if let (Some(rect),Some(screen))=(info.outer_rect,info.monitor_size){let mut x=rect.min.x+self.walk_dir*3.;let max=(screen.x-rect.width()).max(0.);if x<=0. || x>=max {self.walk_dir = -self.walk_dir;x=x.clamp(0.,max);}ctx.send_viewport_cmd(egui::ViewportCommand::OuterPosition(egui::pos2(x,rect.min.y)));}}
 let t=self.started.elapsed().as_secs_f32();
 egui::CentralPanel::default().frame(egui::Frame::NONE).show(ctx,|ui|{

 egui::Frame::new().fill(C::from_rgb(250,244,237)).corner_radius(12).inner_margin(7).show(ui,|ui|{ui.label(RichText::new(&self.msg).color(C::from_rgb(91,72,65)));});
 let (r,resp)=ui.allocate_exact_size(Vec2::new(ui.available_width(),300.),egui::Sense::click_and_drag());
 if resp.is_pointer_button_down_on(){if self.press.is_none(){self.press=Some(Instant::now());self.held=false;}if !self.held && !resp.dragged() && self.press.is_some_and(|p|p.elapsed().as_millis()>700){self.held=true;self.pending=None;self.clicks=0;self.interact(Action::Heart);}}else{self.press=None;}
 if resp.drag_started(){self.held=true;self.clicks=0;self.pending=None;self.act(Action::Surprise);ctx.send_viewport_cmd(egui::ViewportCommand::StartDrag);}
 if resp.clicked() && !self.held{if let Some(pos)=resp.interact_pointer_pos(){let x=(pos.x-r.left())/r.width();let y=(pos.y-r.top())/r.height();self.click_zone=if y<0.22{1}else if y<0.40{2}else if x<0.37 && y<0.72{3}else{0};}self.clicks+=1;self.pending=Some(Instant::now());}
 if resp.hovered(){let since=*self.hover_since.get_or_insert_with(Instant::now);if !self.hover_done && since.elapsed().as_secs_f32()>1.4 && self.action==Action::Idle && self.pending.is_none(){self.hover_done=true;self.act(Action::Curious);}}else{self.hover_since=None;self.hover_done=false;}
 resp.context_menu(|ui|{if ui.button(if self.panel{"收起设置"}else{"设置"}).clicked(){self.toggle(ctx);ui.close_menu();}if ui.button("退出").clicked(){self.save();ctx.send_viewport_cmd(egui::ViewportCommand::Close);ui.close_menu();}ui.separator();egui::ScrollArea::vertical().max_height(220.).show(ui,|ui|{for a in Action::ALL{if ui.button(a.label()).clicked(){self.interact(a);ui.close_menu();}}});});
 let idx=match self.action{Action::Wave=>18+((t*5.0) as usize%4),Action::Jump=>22+((t*7.0) as usize%6),Action::Heart=>28+((t*4.0) as usize%4),Action::Angry=>32+((t*7.0) as usize%6),Action::Walk=>38+((t*9.0) as usize%8),Action::Sleep=>46+((t*2.0) as usize%4),_=>self.action as usize};
 let tex=&self.tex[idx];let size=tex.size_vec2();let height=if matches!(self.action,Action::Sit|Action::Sleep|Action::Read|Action::Drink|Action::Eat|Action::Cat){r.height()*0.72}else{r.height()-12.};
 let scale=(r.width()*0.96/size.x).min(height/size.y).min(1.0/ctx.pixels_per_point());
 let dims=size*scale;let dest=egui::Rect::from_center_size(egui::pos2(r.center().x,r.bottom()-7.-dims.y/2.),dims);let uv=if self.action==Action::Walk && self.walk_dir<0.{egui::Rect::from_min_max(egui::pos2(1.,0.),egui::pos2(0.,1.))}else{egui::Rect::from_min_max(egui::pos2(0.,0.),egui::pos2(1.,1.))};ui.painter().image(tex.id(),dest,uv,C::WHITE);
 let effect=match self.action{Action::Heart=>"♥  ♥",Action::Angry=>"! !",Action::Sleep=>"Z z z",Action::Read=>"学习中…",Action::Eat=>"补充能量 +15",Action::Surprise=>"? !",Action::Birthday=>"生日快乐 ♥",Action::Shy=>"♥",Action::Curious=>"?",Action::Drink=>"奶茶时间",_=>""};if !effect.is_empty() && matches!(self.action,Action::Sleep|Action::Read|Action::Birthday){ui.painter().text(r.center_top()+Vec2::new(0.,6.),egui::Align2::CENTER_TOP,effect,egui::FontId::proportional(21.),C::from_rgb(205,105,135));}
 if self.panel{egui::Frame::new().fill(C::from_rgb(250,244,237)).corner_radius(12).inner_margin(9).show(ui,|ui|{ui.heading(format!("{} · Lv.{}",self.pet.name,1+self.pet.xp/50));ui.horizontal(|ui|{ui.label("昵称");if ui.text_edit_singleline(&mut self.pet.name).changed(){self.save();}});ui.add(egui::ProgressBar::new(self.pet.mood as f32/100.).text(format!("心情 {}",self.pet.mood)));ui.add(egui::ProgressBar::new(self.pet.food as f32/100.).text(format!("饱食 {}",self.pet.food)));if ui.checkbox(&mut self.pet.auto,"自主行为").changed(){self.save();}ui.label(format!("当前：{} · {}",self.action.label(),self.action.expression()));ui.horizontal(|ui|{ui.label("生日（0为关闭）");let a=ui.add(egui::DragValue::new(&mut self.pet.birthday_month).range(0..=12).suffix(" 月")).changed();let b=ui.add(egui::DragValue::new(&mut self.pet.birthday_day).range(0..=31).suffix(" 日")).changed();if a||b{self.save();} });if ui.button("预览生日祝福").clicked(){self.interact(Action::Birthday);}ui.horizontal(|ui|{if ui.button("喂食").clicked(){self.interact(Action::Eat);}if ui.button("休息").clicked(){self.interact(Action::Sleep);}if ui.button("比心").clicked(){self.interact(Action::Heart);}});ui.horizontal(|ui|{ui.add(egui::DragValue::new(&mut self.minutes).range(1..=120).suffix(" 分钟"));if ui.button("专注").clicked(){self.timer=Some(Instant::now()+Duration::from_secs(self.minutes*60));self.act(Action::Read);}});if let Some(end)=self.timer{let s=end.saturating_duration_since(Instant::now()).as_secs();ui.label(format!("剩余 {:02}:{:02}",s/60,s%60));if ui.button("取消").clicked(){self.timer=None;}}ui.checkbox(&mut self.water,"每小时喝水提醒");if !self.err.is_empty(){ui.colored_label(C::RED,&self.err);}});}
 });
 }
}
fn main()->eframe::Result<()>{eframe::run_native("小灰 · 桌面伙伴",eframe::NativeOptions{viewport:egui::ViewportBuilder::default().with_inner_size([270.,395.]).with_decorations(false).with_transparent(true).with_always_on_top(),..Default::default()},Box::new(|cc|Ok(Box::new(App::new(cc)))))}
fn chinese(ctx: &egui::Context) {
    let mut fonts = egui::FontDefinitions::default();
    for path in [r"C:\Windows\Fonts\msyh.ttc", r"C:\Windows\Fonts\simhei.ttf", "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"] {
        if let Ok(bytes) = std::fs::read(path) {
            fonts.font_data.insert("zh".into(), egui::FontData::from_owned(bytes).into());
            fonts.families.entry(egui::FontFamily::Proportional).or_default().insert(0,"zh".into());
            fonts.families.entry(egui::FontFamily::Monospace).or_default().push("zh".into());
            break;
        }
    }
    ctx.set_fonts(fonts);
    ctx.set_visuals(egui::Visuals::light());
    let mut style = (*ctx.style()).clone();
    style.spacing.item_spacing = egui::vec2(9., 9.);
    ctx.set_style(style);
}
fn data_path(app: &str, file: &str) -> std::path::PathBuf {
    let base = std::env::var_os("LOCALAPPDATA").map(std::path::PathBuf::from).unwrap_or_else(|| std::env::current_dir().unwrap_or_default());
    base.join(app).join(file)
}
fn save_json<T: serde::Serialize>(path: &std::path::Path, value: &T) -> Result<(), String> {
    if let Some(parent) = path.parent() { std::fs::create_dir_all(parent).map_err(|e|e.to_string())?; }
    let bytes = serde_json::to_vec_pretty(value).map_err(|e|e.to_string())?;
    std::fs::write(path, bytes).map_err(|e|e.to_string())
}
