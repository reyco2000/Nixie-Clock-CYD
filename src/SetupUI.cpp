#include "SetupUI.h"

static const int W = 320, H = 240, BAR = 40;
static const lv_color_t BG = LV_COLOR_MAKE(0x14, 0x11, 0x0F);
static const lv_color_t CARD = LV_COLOR_MAKE(0x33, 0x28, 0x20);
static const lv_color_t AMBER = LV_COLOR_MAKE(0xFF, 0x9A, 0x3C);
static const lv_color_t TEXT = LV_COLOR_MAKE(0xF5, 0xE9, 0xDC);
static const lv_color_t DIM = LV_COLOR_MAKE(0xA8, 0x98, 0x88);

static const int FIRST_YEAR = 2024, LAST_YEAR = 2060;
static const int CAL_X[2] = {20, 300}, CAL_Y[2] = {20, 220};

#define UI(e) static_cast<SetupUI*>(lv_event_get_user_data(e))

// ---- Keyboard: every printable ASCII character is reachable ----

#define KEY LV_BUTTONMATRIX_CTRL_POPOVER
#define FN(w) (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_NO_REPEAT | LV_BUTTONMATRIX_CTRL_CLICK_TRIG | LV_BUTTONMATRIX_CTRL_CHECKED | (w))
#define K(w) (lv_buttonmatrix_ctrl_t)(KEY | (w))
#define SPACE(w) (lv_buttonmatrix_ctrl_t)(w)
#define DEL (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_CHECKED | 3)
#define K10 K(2), K(2), K(2), K(2), K(2), K(2), K(2), K(2), K(2), K(2)

static const char* const LOWER[] = {
    "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n",
    "a", "s", "d", "f", "g", "h", "j", "k", "l", "\n",
    "ABC", "z", "x", "c", "v", "b", "n", "m", LV_SYMBOL_BACKSPACE, "\n",
    "1#", "-", " ", ".", LV_SYMBOL_OK, ""};
static const char* const UPPER[] = {
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n",
    "A", "S", "D", "F", "G", "H", "J", "K", "L", "\n",
    "abc", "Z", "X", "C", "V", "B", "N", "M", LV_SYMBOL_BACKSPACE, "\n",
    "1#", "_", " ", ".", LV_SYMBOL_OK, ""};
static const lv_buttonmatrix_ctrl_t LETTER_CTRL[] = {
    K10,
    K(2), K(2), K(2), K(2), K(2), K(2), K(2), K(2), K(2),
    FN(3), K(2), K(2), K(2), K(2), K(2), K(2), K(2), DEL,
    FN(3), K(2), SPACE(8), K(2), FN(4)};
static const char* const SYMBOLS[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "\n",
    "!", "@", "#", "$", "%", "^", "&", "*", "(", ")", "\n",
    "-", "_", "=", "+", "[", "]", "{", "}", "\\", "|", "\n",
    ";", ":", "'", "\"", ",", ".", "<", ">", "/", "?", "\n",
    "abc", "`", "~", " ", LV_SYMBOL_BACKSPACE, LV_SYMBOL_OK, ""};
static const lv_buttonmatrix_ctrl_t SYMBOL_CTRL[] = {
    K10, K10, K10, K10,
    FN(3), K(2), K(2), SPACE(6), DEL, FN(4)};

// ---- Small drawing helpers ----

static lv_obj_t* shape(lv_obj_t* parent, int w, int h, int dx, int dy, int radius, int border, lv_color_t color) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  if (border) {
    lv_obj_set_style_border_width(o, border, 0);
    lv_obj_set_style_border_color(o, color, 0);
  } else {
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  }
  lv_obj_align(o, LV_ALIGN_CENTER, dx, dy);
  return o;
}

static lv_obj_t* iconBox(lv_obj_t* parent) {
  lv_obj_t* box = shape(parent, 34, 34, 0, 0, 0, 0, AMBER);
  lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
  return box;
}

static void clockIcon(lv_obj_t* box) {
  shape(box, 32, 32, 0, 0, 16, 3, AMBER);
  shape(box, 3, 11, 0, -5, 1, 0, AMBER);
  shape(box, 9, 3, 4, 0, 1, 0, AMBER);
}

static void globeIcon(lv_obj_t* box) {
  shape(box, 32, 32, 0, 0, 16, 2, AMBER);
  shape(box, 16, 32, 0, 0, 8, 2, AMBER);
  shape(box, 30, 2, 0, 0, 0, 0, AMBER);
}

static void targetIcon(lv_obj_t* box) {
  shape(box, 22, 22, 0, 0, 11, 3, AMBER);
  shape(box, 34, 2, 0, 0, 0, 0, AMBER);
  shape(box, 2, 34, 0, 0, 0, 0, AMBER);
}

static lv_obj_t* text(lv_obj_t* parent, const char* s, const lv_font_t* font, lv_color_t color) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, s);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, color, 0);
  return l;
}

static lv_obj_t* button(lv_obj_t* parent, const char* label, lv_color_t bg, lv_color_t fg, lv_event_cb_t cb, void* user) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_set_style_bg_color(b, bg, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  lv_obj_center(text(b, label, &lv_font_montserrat_18, fg));
  return b;
}

// ---- LVGL plumbing ----

void SetupUI::initLvgl() {
  static uint8_t buffer[W * 20 * 2] __attribute__((aligned(4)));
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });

  lv_display_t* disp = lv_display_create(W, H);
  lv_display_set_user_data(disp, display.getTFT());
  lv_display_set_buffers(disp, buffer, nullptr, sizeof buffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t* a, uint8_t* px) {
    auto* tft = static_cast<TFT_eSPI*>(lv_display_get_user_data(d));
    tft->pushImage(a->x1, a->y1, lv_area_get_width(a), lv_area_get_height(a), (uint16_t*)px);
    lv_display_flush_ready(d);
  });
  lv_theme_default_init(disp, AMBER, AMBER, true, &lv_font_montserrat_14);

  lv_indev_t* touch = lv_indev_create();
  lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
  lv_indev_set_user_data(touch, this);
  lv_indev_set_read_cb(touch, [](lv_indev_t* i, lv_indev_data_t* data) {
    auto* ui = static_cast<SetupUI*>(lv_indev_get_user_data(i));
    int x, y;
    if (ui->current != Screen::Calibrate && ui->display.readTouch(x, y)) {
      data->point.x = x;
      data->point.y = y;
      data->state = LV_INDEV_STATE_PRESSED;
    } else {
      data->state = LV_INDEV_STATE_RELEASED;
    }
  });
  root = lv_screen_active();
  ready = true;
}

void SetupUI::open(bool cancelAllowed, int tz, const DateTime& t) {
  if (!ready) initLvgl();
  canCancel = cancelAllowed;
  tzMinutes = tz;
  startTime = t;
  scanned = false;
  networks.clear();
  isOpen = true;
  lv_display_trigger_activity(nullptr);
  build(Screen::Home);
  lv_obj_invalidate(root);
}

void SetupUI::close() {
  isOpen = false;
  current = next = Screen::None;
  lv_obj_clean(root);
}

void SetupUI::loop() {
  if (!isOpen) return;
  lv_timer_handler();
  if (next != Screen::None) build(next);
  if (current == Screen::Calibrate) calibrationStep();
}

void SetupUI::build(Screen s) {
  next = Screen::None;
  current = s;
  list = input = hint = target = nullptr;
  lv_obj_clean(root);
  lv_obj_set_style_bg_color(root, BG, 0);
  lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
  switch (s) {
    case Screen::Home: buildHome(); break;
    case Screen::Networks: buildNetworks(); break;
    case Screen::OtherNetwork:
    case Screen::Password: buildTyping(); break;
    case Screen::Connecting:
    case Screen::Failed:
    case Screen::Connected: buildStatus(); break;
    case Screen::DateAndTime: buildDateTime(); break;
    case Screen::Timezone: buildTimezone(); break;
    case Screen::Calibrate: buildCalibrate(); break;
    case Screen::None: break;
  }
}

lv_obj_t* SetupUI::header(const char* icon, const char* title, Screen back) {
  backTo = back;
  int x = 10;
  if (icon) {
    lv_obj_set_pos(text(root, icon, &lv_font_montserrat_18, AMBER), x, 10);
    x = 36;
  } else {
    lv_obj_t* b = button(root, LV_SYMBOL_LEFT, CARD, AMBER, [](lv_event_t* e) {
      if (UI(e)->current == Screen::Connecting) UI(e)->actions.stopConnecting();
      UI(e)->go(UI(e)->backTo);
    }, this);
    lv_obj_set_pos(b, 4, 3);
    lv_obj_set_size(b, 44, BAR - 6);
    x = 58;
  }
  lv_obj_t* l = text(root, title, &lv_font_montserrat_18, TEXT);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_set_size(l, W - x - 60, 22);
  lv_obj_set_pos(l, x, 10);
  return l;
}

lv_obj_t* SetupUI::headerButton(const char* icon, lv_event_cb_t cb) {
  lv_obj_t* b = button(root, icon, CARD, AMBER, cb, this);
  lv_obj_set_size(b, 48, BAR - 6);
  lv_obj_align(b, LV_ALIGN_TOP_RIGHT, -4, 3);
  return b;
}

// ---- Home ----

lv_obj_t* SetupUI::tile(int col, int row, const char* name, lv_event_cb_t cb) {
  lv_obj_t* b = button(root, name, CARD, TEXT, cb, this);
  lv_obj_set_size(b, 150, 72);
  lv_obj_set_pos(b, 7 + col * 156, BAR + 2 + row * 77);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_t* label = lv_obj_get_child(b, 0);
  lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
  lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -6);
  lv_obj_t* box = iconBox(b);
  lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 8);
  return box;
}

void SetupUI::buildHome() {
  header(LV_SYMBOL_SETTINGS, "Setup", Screen::Home);
  if (canCancel) headerButton(LV_SYMBOL_CLOSE, [](lv_event_t* e) { UI(e)->actions.cancel(); });

  lv_obj_t* wifi = tile(0, 0, "WiFi", [](lv_event_t* e) { UI(e)->go(Screen::Networks); });
  lv_obj_center(text(wifi, LV_SYMBOL_WIFI, &lv_font_montserrat_28, AMBER));
  clockIcon(tile(1, 0, "Date & time", [](lv_event_t* e) { UI(e)->go(Screen::DateAndTime); }));

  char name[32], tz[12];
  formatTimezone(tzMinutes, tz, sizeof tz);
  snprintf(name, sizeof name, "Timezone  %s", tz);
  globeIcon(tile(0, 1, name, [](lv_event_t* e) { UI(e)->go(Screen::Timezone); }));
  targetIcon(tile(1, 1, "Calibrate touch", [](lv_event_t* e) { UI(e)->go(Screen::Calibrate); }));

  lv_obj_t* phone = text(root, "Or by phone: join WiFi NixieClock-AP\nand open 192.168.4.1", &lv_font_montserrat_14, DIM);
  lv_obj_set_style_text_align(phone, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(phone, LV_ALIGN_BOTTOM_MID, 0, -3);
}

// ---- WiFi ----

void SetupUI::buildNetworks() {
  header(nullptr, "Choose your WiFi", Screen::Home);
  headerButton(LV_SYMBOL_REFRESH, [](lv_event_t* e) {
    UI(e)->scanned = false;
    UI(e)->go(Screen::Networks);
  });
  list = lv_obj_create(root);
  lv_obj_set_size(list, W, H - BAR);
  lv_obj_set_pos(list, 0, BAR);
  lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 6, 0);
  lv_obj_set_style_pad_row(list, 5, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  fillNetworks();
  if (!scanned) actions.scan();
}

void SetupUI::setNetworks(const std::vector<NetInfo>& found) {
  networks = found;
  scanned = true;
  if (current == Screen::Networks && next == Screen::None) fillNetworks();
}

void SetupUI::fillNetworks() {
  lv_obj_clean(list);
  auto row = [this](const char* icon, const char* name, bool locked, lv_event_cb_t cb) {
    lv_obj_t* b = button(list, icon, CARD, AMBER, cb, this);
    lv_obj_set_size(b, LV_PCT(100), 42);
    lv_obj_align(lv_obj_get_child(b, 0), LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t* l = text(b, name, &lv_font_montserrat_18, TEXT);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_size(l, 210, 22);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 34, 0);
    if (locked) {
      lv_obj_align(shape(b, 12, 14, 0, 0, 6, 2, DIM), LV_ALIGN_RIGHT_MID, -2, -4);
      lv_obj_align(shape(b, 16, 11, 0, 0, 2, 0, DIM), LV_ALIGN_RIGHT_MID, 0, 4);
    }
  };
  if (!scanned) {
    lv_obj_t* wait = text(list, "Looking for networks...", &lv_font_montserrat_18, DIM);
    lv_obj_set_style_pad_all(wait, 10, 0);
  } else if (networks.empty()) {
    lv_obj_t* none = text(list, "No networks found", &lv_font_montserrat_18, DIM);
    lv_obj_set_style_pad_all(none, 10, 0);
  }
  for (NetInfo& n : networks) {
    row(LV_SYMBOL_WIFI, n.ssid.c_str(), n.locked, [](lv_event_t* e) {
      SetupUI* ui = UI(e);
      lv_obj_t* b = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
      const NetInfo& net = ui->networks[lv_obj_get_index(b)];
      if (net.ssid != ui->ssid) ui->pass = "";
      ui->ssid = net.ssid;
      if (net.locked) {
        ui->go(Screen::Password);
      } else {
        ui->pass = "";
        ui->actions.connect(ui->ssid, "");
      }
    });
  }
  row(LV_SYMBOL_PLUS, "Other network...", false, [](lv_event_t* e) { UI(e)->go(Screen::OtherNetwork); });
}

void SetupUI::buildTyping() {
  bool isPassword = current == Screen::Password;
  header(nullptr, isPassword ? ssid.c_str() : "Network name", Screen::Networks);

  input = lv_textarea_create(root);
  lv_textarea_set_one_line(input, true);
  lv_textarea_set_max_length(input, isPassword ? 64 : 32);
  lv_textarea_set_password_mode(input, isPassword);
  lv_textarea_set_placeholder_text(input, isPassword ? "Password" : "Type the WiFi name");
  lv_textarea_set_text(input, isPassword ? pass.c_str() : "");
  lv_obj_set_style_text_font(input, &lv_font_montserrat_18, 0);
  lv_obj_set_style_pad_ver(input, 5, 0);
  lv_obj_set_pos(input, 4, BAR);
  lv_obj_set_width(input, W - 8);
  lv_obj_add_state(input, LV_STATE_FOCUSED);
  if (isPassword) {
    headerButton(LV_SYMBOL_EYE_OPEN, [](lv_event_t* e) {
      bool hidden = !lv_textarea_get_password_mode(UI(e)->input);
      lv_textarea_set_password_mode(UI(e)->input, hidden);
      lv_obj_t* b = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
      lv_label_set_text(lv_obj_get_child(b, 0), hidden ? LV_SYMBOL_EYE_OPEN : LV_SYMBOL_EYE_CLOSE);
    });
  }

  lv_obj_t* kb = lv_keyboard_create(root);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_LOWER, LOWER, LETTER_CTRL);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_UPPER, UPPER, LETTER_CTRL);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_SPECIAL, SYMBOLS, SYMBOL_CTRL);
  lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_keyboard_set_popovers(kb, true);
  lv_keyboard_set_textarea(kb, input);
  lv_obj_set_size(kb, W, H - BAR - 36);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_pad_all(kb, 2, 0);
  lv_obj_set_style_pad_gap(kb, 3, 0);
  lv_obj_set_style_text_font(kb, &lv_font_montserrat_18, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(kb, BG, 0);
  lv_obj_add_event_cb(kb, [](lv_event_t* e) { UI(e)->onTypingDone(); }, LV_EVENT_READY, this);
}

void SetupUI::onTypingDone() {
  String typed = lv_textarea_get_text(input);
  if (current == Screen::OtherNetwork) {
    if (typed.length() == 0) return;
    if (typed != ssid) pass = "";
    ssid = typed;
    go(Screen::Password);
    return;
  }
  pass = typed;
  // WPA needs 8 or more; empty means an open network.
  if (typed.length() > 0 && typed.length() < 8) {
    failure = "A password has at least 8 characters";
    go(Screen::Failed);
    return;
  }
  actions.connect(ssid, pass);
}

// ---- Connecting / failed / connected ----

void SetupUI::showConnecting(const String& s, const String& p) {
  ssid = s;
  pass = p;
  go(Screen::Connecting);
}

void SetupUI::showFailure(const char* reason) {
  failure = reason;
  go(Screen::Failed);
}

void SetupUI::showConnected() { go(Screen::Connected); }

void SetupUI::buildStatus() {
  if (current == Screen::Connected) {
    lv_obj_align(shape(root, 80, 80, 0, 0, 40, 4, AMBER), LV_ALIGN_CENTER, 0, -30);
    lv_obj_align(text(root, LV_SYMBOL_OK, &lv_font_montserrat_28, AMBER), LV_ALIGN_CENTER, 0, -30);
    lv_obj_align(text(root, "Connected!", &lv_font_montserrat_28, TEXT), LV_ALIGN_CENTER, 0, 40);
    return;
  }
  header(nullptr, ssid.c_str(), Screen::Networks);
  if (current == Screen::Connecting) {
    lv_obj_t* spin = lv_spinner_create(root);
    lv_obj_set_size(spin, 70, 70);
    lv_obj_align(spin, LV_ALIGN_CENTER, 0, -10);
    lv_obj_align(text(root, "Connecting...", &lv_font_montserrat_18, TEXT), LV_ALIGN_CENTER, 0, 55);
    return;
  }
  lv_obj_align(text(root, LV_SYMBOL_WARNING, &lv_font_montserrat_28, AMBER), LV_ALIGN_CENTER, 0, -45);
  lv_obj_align(text(root, failure.c_str(), &lv_font_montserrat_14, TEXT), LV_ALIGN_CENTER, 0, 0);
  lv_obj_t* again = button(root, LV_SYMBOL_EDIT "  Try again", AMBER, BG, [](lv_event_t* e) { UI(e)->go(Screen::Password); }, this);
  lv_obj_set_size(again, 180, 48);
  lv_obj_align(again, LV_ALIGN_BOTTOM_MID, 0, -20);
}

// ---- Date, time and timezone ----

lv_obj_t* SetupUI::roller(const char* label, const char* options, int selected, int x, int width) {
  if (label) {
    lv_obj_t* l = text(root, label, &lv_font_montserrat_14, DIM);
    lv_obj_set_width(l, width);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(l, x, BAR + 8);
  }
  lv_obj_t* r = lv_roller_create(root);
  lv_obj_set_style_text_font(r, &lv_font_montserrat_18, 0);
  lv_obj_set_style_bg_color(r, CARD, 0);
  lv_obj_set_style_bg_color(r, AMBER, LV_PART_SELECTED);
  lv_obj_set_style_text_color(r, BG, LV_PART_SELECTED);
  lv_obj_set_style_text_line_space(r, 16, 0);
  lv_obj_set_style_pad_hor(r, 2, 0);
  lv_roller_set_options(r, options, LV_ROLLER_MODE_NORMAL);
  lv_roller_set_selected(r, selected, LV_ANIM_OFF);
  lv_obj_set_size(r, width, H - BAR - 40);
  lv_obj_set_pos(r, x, BAR + 30);
  return r;
}

static String numbers(int from, int to) {
  String s;
  char n[8];
  for (int i = from; i <= to; i++) {
    snprintf(n, sizeof n, i == from ? "%02d" : "\n%02d", i);
    s += n;
  }
  return s;
}

void SetupUI::buildDateTime() {
  header(nullptr, "Date & time", Screen::Home);
  headerButton(LV_SYMBOL_OK, [](lv_event_t* e) { UI(e)->actions.setTime(UI(e)->pickedTime()); });
  const DateTime& t = startTime;
  int y = constrain(t.year, FIRST_YEAR, LAST_YEAR);
  year = roller("Year", numbers(FIRST_YEAR, LAST_YEAR).c_str(), y - FIRST_YEAR, 6, 72);
  month = roller("Month", "Jan\nFeb\nMar\nApr\nMay\nJun\nJul\nAug\nSep\nOct\nNov\nDec", t.month - 1, 82, 60);
  day = roller("Day", numbers(1, daysInMonth(y, t.month)).c_str(), t.day - 1, 146, 48);
  hour = roller("Hour", numbers(0, 23).c_str(), t.hour, 206, 50);
  minute = roller("Min", numbers(0, 59).c_str(), t.minute, 262, 50);
  for (lv_obj_t* r : {year, month})
    lv_obj_add_event_cb(r, [](lv_event_t* e) { UI(e)->updateDays(); }, LV_EVENT_VALUE_CHANGED, this);
}

void SetupUI::updateDays() {
  int count = daysInMonth(FIRST_YEAR + lv_roller_get_selected(year), lv_roller_get_selected(month) + 1);
  int selected = lv_roller_get_selected(day);
  if ((int)lv_roller_get_option_count(day) == count) return;
  lv_roller_set_options(day, numbers(1, count).c_str(), LV_ROLLER_MODE_NORMAL);
  lv_roller_set_selected(day, min(selected, count - 1), LV_ANIM_OFF);
}

DateTime SetupUI::pickedTime() const {
  DateTime t = {};
  t.year = FIRST_YEAR + lv_roller_get_selected(year);
  t.month = lv_roller_get_selected(month) + 1;
  // A wheel still spinning may not have updated the day list yet.
  t.day = min<int>(lv_roller_get_selected(day) + 1, daysInMonth(t.year, t.month));
  t.hour = lv_roller_get_selected(hour);
  t.minute = lv_roller_get_selected(minute);
  return t;
}

void SetupUI::buildTimezone() {
  header(nullptr, "Timezone", Screen::Home);
  headerButton(LV_SYMBOL_OK, [](lv_event_t* e) {
    SetupUI* ui = UI(e);
    ui->tzMinutes = TIMEZONES[lv_roller_get_selected(ui->zone)];
    ui->actions.setTimezone(ui->tzMinutes);
    ui->go(Screen::Home);
  });
  String options;
  char name[12];
  for (int i = 0; i < TIMEZONE_COUNT; i++) {
    formatTimezone(TIMEZONES[i], name, sizeof name);
    if (i) options += '\n';
    options += name;
  }
  zone = roller(nullptr, options.c_str(), max(0, timezoneIndex(tzMinutes)), 70, 180);
}

// ---- Touch calibration ----

void SetupUI::buildCalibrate() {
  calPoint = calSamples = 0;
  calSumX = calSumY = 0;
  calReleased = false;
  calTouchedAt = millis();
  lv_obj_align(text(root, "Tap the centre of the cross", &lv_font_montserrat_18, TEXT), LV_ALIGN_CENTER, 0, -10);
  hint = text(root, "1 of 2", &lv_font_montserrat_14, DIM);
  lv_obj_align(hint, LV_ALIGN_CENTER, 0, 18);
  target = iconBox(root);
  targetIcon(target);
  lv_obj_align(target, LV_ALIGN_TOP_LEFT, CAL_X[0] - 17, CAL_Y[0] - 17);
}

void SetupUI::calibrationStep() {
  if (millis() - calPolledAt < 15) return;
  calPolledAt = millis();
  int x, y;
  if (display.readRawTouch(x, y)) {
    calTouchedAt = millis();
    lv_display_trigger_activity(nullptr);
    if (!calReleased) return;
    // The first readings of a press are noisy.
    if (++calSamples > 3) {
      calSumX += x;
      calSumY += y;
    }
    return;
  }
  calReleased = true;
  if (calSamples < 8) {
    calSamples = 0;
    calSumX = calSumY = 0;
    if (millis() - calTouchedAt > 30000) go(Screen::Home);
    return;
  }
  calX[calPoint] = calSumX / (calSamples - 3);
  calY[calPoint] = calSumY / (calSamples - 3);
  calSamples = 0;
  calSumX = calSumY = 0;
  if (calPoint == 0) {
    calPoint = 1;
    lv_label_set_text(hint, "2 of 2");
    lv_obj_align(target, LV_ALIGN_TOP_LEFT, CAL_X[1] - 17, CAL_Y[1] - 17);
    return;
  }
  TouchCal cal;
  if (calibrateAxis(calX[0], calX[1], CAL_X[0], CAL_X[1], W, cal.xMin, cal.xMax) &&
      calibrateAxis(calY[0], calY[1], CAL_Y[0], CAL_Y[1], H, cal.yMin, cal.yMax)) {
    actions.setCalibration(cal);
    go(Screen::Home);
  } else {
    calPoint = 0;
    lv_label_set_text(hint, "That didn't work. Start again: 1 of 2");
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, 18);
    lv_obj_align(target, LV_ALIGN_TOP_LEFT, CAL_X[0] - 17, CAL_Y[0] - 17);
  }
}
