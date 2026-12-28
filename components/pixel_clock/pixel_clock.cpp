#include "pixel_clock.h"

#include "esphome/core/defines.h"
#ifdef USE_API
#include "esphome/components/api/custom_api_device.h"
#endif

#include <algorithm>
#include <string>
#include <vector>

#ifdef USE_ESP32
#ifdef PIXEL_CLOCK_ADV_BOOT
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_6 || defined PIXEL_CLOCK_ADV_BOOT_MODE_7
#define CHECK_BIT(var, pos) (var & (1 << pos))
#endif
#endif
#endif

namespace esphome::pixel_clock {
/**
 * @brief Construct a new PixelClock::PixelClock object
 *
 */
PixelClock::PixelClock() : PollingComponent(POLLINGINTERVAL) {
  this->show_display = true;
  this->display_indicator = 0;
  this->icon_to_9 = 0;
  this->clock_time = 10;
  this->icon_count = 0;
  this->hue_ = 180;
  this->rainbow_color = Color(CA_RED, CA_GREEN, CA_BLUE);
  this->info_lcolor = Color(CG_GREY, CG_GREY, CG_GREY);
  this->info_rcolor = Color(CG_GREY * 2, CG_GREY * 2, CG_GREY * 2);
  this->solid_color = Color(C_RED, C_GREEN, C_BLUE);
  this->calendar_color = Color(C_RED, C_BLACK, C_BLACK);
  this->next_action_time = 0.0;
  this->last_scroll_time = 0;
  this->screen_pointer = MAXQUEUE;
  this->is_running = false;
  this->set_today_color();
  this->set_weekday_color();
  this->night_mode = false;
  this->weekday_accent = false;

#ifdef PIXEL_CLOCK_ICINDICATOR
  this->icon_indicator_y_pos = 7;
  this->icon_indicator_height = 1;
#endif

#ifdef PIXEL_CLOCK_GAUGE
  this->display_gauge = false;
#endif

#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  this->vertical_scroll = false;
#endif

#ifdef USE_ESP32
#ifdef PIXEL_CLOCK_ADV_BOOT
  this->boot_logo = nullptr;
#endif
#endif

  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    this->queue[i] = new PixelClock_Queue(this);
  }

#ifdef PIXEL_CLOCK_ADV_CLOCK
  this->info_clock_lcolor = Color(CG_GREY, CG_GREY, CG_GREY);
  this->info_clock_rcolor = Color(CG_GREY * 2, CG_GREY * 2, CG_GREY * 2);

  this->set_clock_color();
  this->set_adv_clock_color();
#endif

#ifdef PIXEL_CLOCK_MULTICOLOR_TEXT
  std::vector<std::tuple<Color, std::string, uint16_t>>().swap(this->text_for_draw);
#endif
}

/**
 * @brief display alarm indicator on the top right side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-3
 */
void PixelClock::show_alarm(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->alarm_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 4, 3, 0);
    ESP_LOGD(TAG, "Show alarm (top right) size: %d color r: %d g: %d b: %d", (int) (size % 4), (int) r, (int) g,
             (int) b);
  } else {
    this->hide_alarm();
  }
}

#ifdef PIXEL_CLOCK_RCINDICATOR
/**
 * @brief display a indicator on the center right side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-4
 */
void PixelClock::show_rcindicator(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->rcindicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 5, 4, 3);
    ESP_LOGD(TAG, "Show indicator (center right) size: %d r: %d g: %d b: %d", (int) (size % 5), (int) r, (int) g,
             (int) b);
  } else {
    this->hide_rcindicator();
  }
}
#endif

#ifdef PIXEL_CLOCK_RBINDICATOR
/**
 * @brief display a indicator on the bottom right side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-3
 */
void PixelClock::show_rindicator(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->rbindicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 4, 3, 7);
    ESP_LOGD(TAG, "Show indicator (bottom right) size: %d r: %d g: %d b: %d", (int) (size % 4), (int) r, (int) g,
             (int) b);
  } else {
    this->hide_rindicator();
  }
}
#endif

#ifdef PIXEL_CLOCK_LTINDICATOR
/**
 * @brief display a indicator on the top left side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-3
 */
void PixelClock::show_ltindicator(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->ltindicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 4, 3, 10);
    ESP_LOGD(TAG, "Show indicator (top left) size: %d r: %d g: %d b: %d", (int) (size % 4), (int) r, (int) g, (int) b);
  } else {
    this->hide_ltindicator();
  }
}
#endif

#ifdef PIXEL_CLOCK_LCINDICATOR
/**
 * @brief display a indicator on the center left side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-4
 */
void PixelClock::show_lcindicator(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->lcindicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 5, 4, 13);
    ESP_LOGD(TAG, "Show indicator (center left) size: %d r: %d g: %d b: %d", (int) (size % 5), (int) r, (int) g,
             (int) b);
  } else {
    this->hide_lcindicator();
  }
}
#endif

#ifdef PIXEL_CLOCK_LBINDICATOR
/**
 * @brief display a indicator on the bottom left side
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-3
 */
void PixelClock::show_lindicator(int32_t r, int32_t g, int32_t b, int32_t size) {
  if (size > 0) {
    this->lbindicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 4, 3, 17);
    ESP_LOGD(TAG, "Show indicator (bottom left) size: %d r: %d g: %d b: %d", (int) (size % 4), (int) r, (int) g,
             (int) b);
  } else {
    this->hide_lindicator();
  }
}
#endif

#ifdef PIXEL_CLOCK_ICINDICATOR
/**
 * @brief line indicator in the Icons area on the specified screen
 *
 * @param r red
 * @param g green
 * @param b blue
 * @param size 1-10
 * @param pos ??
 * @param height ??
 */
void PixelClock::show_icon_indicator(int32_t r, int32_t g, int32_t b, int32_t size, int32_t pos, int32_t height) {
  if (size > 0) {
    this->icon_indicator_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
    this->display_indicator = this->IntToBits(this->display_indicator, size % 11, 8, 20);
    this->icon_indicator_height = height;
    this->icon_indicator_y_pos = pos;
    ESP_LOGD(TAG, "Show icon_indicator size: %d height: %d r: %d g: %d b: %d pos: %d", (int) (size % 11), (int) height,
             (int) r, (int) g, (int) b, (int) pos);
  } else {
    this->hide_icon_indicator();
  }
}
#endif

/**
 * @brief hides the alarm indicator
 *
 */
void PixelClock::hide_alarm() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 3, 0);
  ESP_LOGD(TAG, "Hide alarm indicator");
}

#ifdef PIXEL_CLOCK_RCINDICATOR
/**
 * @brief hides the right center indicator
 *
 */
void PixelClock::hide_rcindicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 4, 3);
  ESP_LOGD(TAG, "Hide indicator (center right)");
}
#endif

#ifdef PIXEL_CLOCK_RBINDICATOR
/**
 * @brief hides the right bottom indicator
 *
 */
void PixelClock::hide_rindicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 3, 7);
  ESP_LOGD(TAG, "Hide indicator (bottom right)");
}
#endif

#ifdef PIXEL_CLOCK_LTINDICATOR
/**
 * @brief * @brief hides the left top indicator
 *
 */
void PixelClock::hide_ltindicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 3, 10);
  ESP_LOGD(TAG, "Hide indicator (top left)");
}
#endif

#ifdef PIXEL_CLOCK_LCINDICATOR
/**
 * @brief * @brief hides the left center indicator
 *
 */
void PixelClock::hide_lcindicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 4, 13);
  ESP_LOGD(TAG, "Hide indicator (center left)");
}
#endif

#ifdef PIXEL_CLOCK_LBINDICATOR
/**
 * @brief * @brief hides the left bottom indicator
 *
 */
void PixelClock::hide_lindicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 3, 17);
  ESP_LOGD(TAG, "Hide indicator (bottom left)");
}
#endif

#ifdef PIXEL_CLOCK_ICINDICATOR
/**
 * @brief hides the icon indicator
 */
void PixelClock::hide_icon_indicator() {
  this->display_indicator = this->IntToBits(this->display_indicator, 0, 8, 20);
  ESP_LOGD(TAG, "Hide icon indicator");
}
#endif

/**
 * @brief turns display off
 *
 */
void PixelClock::set_display_off() {
  this->show_display = false;
  ESP_LOGD(TAG, "Display off");

  if (this->is_running) {
    this->display->clear();
  }

  for (auto *t : on_show_display_triggers_) {
    t->process(this->show_display);
  }
}

/**
 * @brief turns display on
 *
 */
void PixelClock::set_display_on() {
  this->show_display = true;
  ESP_LOGD(TAG, "Display on");

  for (auto *t : on_show_display_triggers_) {
    t->process(this->show_display);
  }
}

/**
 * @brief end night mode
 *
 */
void PixelClock::set_night_mode_off() {
  this->night_mode = false;
  ESP_LOGD(TAG, "Night mode off");

  for (auto *t : on_night_mode_triggers_) {
    t->process(this->night_mode);
  }
}

/**
 * @brief  in night mode not all screens are shown
 *
 */
void PixelClock::set_night_mode_on() {
  this->night_mode = true;
  ESP_LOGD(TAG, "Night mode on");

  for (auto *t : on_night_mode_triggers_) {
    t->process(this->night_mode);
  }
}

void PixelClock::set_weekday_accent_off() {
  this->weekday_accent = false;
  ESP_LOGD(TAG, "Weekday accent off");
}

/**
 * @brief turns on the display of small days (accent) of the week when brightness is insufficient
 *
 */
void PixelClock::set_weekday_accent_on() {
  this->weekday_accent = true;
  ESP_LOGD(TAG, "Weekday accent on");
}

/**
 * @brief sets the default color for the line indication the actuall day of week
 *
 * @param r
 * @param g
 * @param b
 */
void PixelClock::set_today_color(int32_t r, int32_t g, int32_t b) {
  this->today_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  ESP_LOGD(TAG, "Set default today color r: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

/**
 * @brief sets the default color for the line indication the other days
 *
 * @param r
 * @param g
 * @param b
 */
void PixelClock::set_weekday_color(int32_t r, int32_t g, int32_t b) {
  this->weekday_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  ESP_LOGD(TAG, "Set default weekday color: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

/**
 * @brief some mode look better with wider icons
 *
 * @param mode the screen mode
 */
void PixelClock::expand_icon_to_9(int32_t mode) {
  this->icon_to_9 = mode;
  ESP_LOGD(TAG, "Icon expanded to 9 mode: %d", (int) mode);
}

/**
 * @brief helper to check trailing chars for behavior selection
 *
 * @param fullString the text to examine
 * @param ending the characters to look for
 * @return true
 * @return false
 */
bool PixelClock::string_has_ending(std::string const &fullString, std::string const &ending) {
  if (fullString.length() >= ending.length()) {
    return (0 == fullString.compare(fullString.length() - ending.length(), ending.length(), ending));
  } else {
    return false;
  }
}

/**
 * @brief Get the icon name object
 *
 * @param iconname icon name with additional parameters after `delim`
 * @param delim the delimiter
 * @return std::string the cleaned up iconname
 */
std::string get_icon_name(const std::string &iconname, char delim = '|') {
  size_t start = iconname.find_first_not_of(delim);
  if (start == std::string::npos) {
    return "";
  }
  size_t end = iconname.find(delim, start);
  return iconname.substr(start, end - start);
}

std::string get_screen_id(const std::string &iconname, char delim = '|') {
  size_t first_start = iconname.find_first_not_of(delim);
  if (first_start == std::string::npos) {
    return "";
  }
  size_t first_end = iconname.find(delim, first_start);
  if (first_end != std::string::npos) {
    size_t second_start = iconname.find_first_not_of(delim, first_end);
    if (second_start != std::string::npos) {
      size_t second_end = iconname.find(delim, second_start);
      return iconname.substr(second_start, second_end - second_start);
    }
  }
  std::string first = iconname.substr(first_start, first_end - first_start);
  return (iconname.find('*') != std::string::npos) ? get_icon_name(first, '_') : first;
}

#ifdef USE_ESP32
#ifdef PIXEL_CLOCK_ADV_BOOT
void PixelClock::set_boot_logo(std::string logo) {
  if (logo == "") {
    delete[] this->boot_logo;
    this->boot_logo = nullptr;
    return;
  }

  if (this->boot_logo == NULL) {
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_0 || defined PIXEL_CLOCK_ADV_BOOT_MODE_1
    this->boot_logo = new Color[256];
#else
    this->boot_logo = new uint8_t[256];
#endif
  }

  JsonDocument doc;
  deserializeJson(doc, logo);
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 256) {
    return;
  }
  // extract the values
  uint16_t i = 0;
  for (JsonVariant v : array) {
    uint16_t buf = v.as<int>();

#if defined PIXEL_CLOCK_ADV_BOOT_MODE_0 || defined PIXEL_CLOCK_ADV_BOOT_MODE_1
    unsigned char b = (((buf) & 0x001F) << 3);
    unsigned char g = (((buf) & 0x07E0) >> 3);  // Fixed: shift >> 5 and << 2
    unsigned char r = (((buf) & 0xF800) >> 8);  // shift >> 11 and << 3
    this->boot_logo[i++] = Color(r, g, b);
#elif defined PIXEL_CLOCK_ADV_BOOT_MODE_6 || defined PIXEL_CLOCK_ADV_BOOT_MODE_7
    this->boot_logo[i++] = (buf > 255) ? 255 : buf;
#else
    this->boot_logo[i++] = (buf == 0) ? 0 : 1;
#endif
  }
}
#endif
#endif

#ifndef USE_ESP8266
void PixelClock::bitmap_screen(std::string text, int32_t lifetime, int32_t screen_time) {
  std::string ic = get_icon_name(text);
  std::string id = "";

  if (text.find('|') != std::string::npos) {
    id = get_screen_id(text);
  }

  JsonDocument doc;
  if (deserializeJson(doc, ic) || !doc.is<JsonArray>()) {
    return;
  }
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 256) {
    return;
  }

#ifdef PIXEL_CLOCK_ADV_BITMAP
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_BITMAP_SCREEN, id);
#else
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_BITMAP_SCREEN);
#endif

#ifdef PIXEL_CLOCK_ADV_BITMAP
  if (screen->bitmap == NULL) {
    screen->bitmap = new Color[256]();
  }
#endif

  // extract the values
  uint16_t i = 0;
  for (JsonVariant v : array) {
    uint16_t buf = v.as<int>();

    unsigned char b = (((buf) & 0x001F) << 3);
    unsigned char g = (((buf) & 0x07E0) >> 3);  // Fixed: shift >> 5 and << 2
    unsigned char r = (((buf) & 0xF800) >> 8);  // shift >> 11 and << 3
    Color c = Color(r, g, b);

#ifdef PIXEL_CLOCK_ADV_BITMAP
    screen->bitmap[i++] = c;
#else
    this->bitmap[i++] = c;
#endif
  }

  screen->icon_name = id;
  screen->text = "";
  screen->mode = MODE_BITMAP_SCREEN;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  if (id == "") {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap", (uint8_t) screen->mode);
    }
  } else {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap: " + id, (uint8_t) screen->mode);
    }
  }
  ESP_LOGD(TAG, "Bitmap screen: lifetime: %d screen_time: %d", (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::bitmap_small(std::string icon, std::string text, int32_t lifetime, int32_t screen_time,
                              bool default_font, int32_t r, int32_t g, int32_t b) {
  std::string ic = get_icon_name(icon);
  std::string id = "";

  if (icon.find('|') != std::string::npos) {
    id = get_screen_id(icon);
  }

  JsonDocument doc;
  if (deserializeJson(doc, ic) || !doc.is<JsonArray>()) {
    return;
  }
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 64) {
    return;
  }

  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_BITMAP_SMALL, id);

  screen->text = text;
  screen->icon_name = id;
  screen->text_color = Color(r, g, b);
  screen->mode = MODE_BITMAP_SMALL;
  screen->default_font = default_font;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }

  if (screen->sbitmap == NULL) {
    screen->sbitmap = new Color[64]();
  }

  // extract the values
  uint16_t i = 0;
  for (JsonVariant v : array) {
    uint16_t buf = v.as<int>();

    unsigned char b = (((buf) & 0x001F) << 3);
    unsigned char g = (((buf) & 0x07E0) >> 3);  // Fixed: shift >> 5 and << 2
    unsigned char r = (((buf) & 0xF800) >> 8);  // shift >> 11 and << 3
    Color c = Color(r, g, b);

    screen->sbitmap[i++] = c;
  }

  if (id == "") {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap small", (uint8_t) screen->mode);
    }
    ESP_LOGD(TAG, "Small bitmap screen: text: %s lifetime: %d screen_time: %d", text.c_str(), (int) lifetime,
             (int) screen_time);
  } else {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap small: " + id, (uint8_t) screen->mode);
    }
    ESP_LOGD(TAG, "Small bitmap screen: id: %s text: %s lifetime: %d screen_time: %d", id.c_str(), text.c_str(),
             (int) lifetime, (int) screen_time);
  }
  screen->status();
}

void PixelClock::rainbow_bitmap_small(std::string icon, std::string text, int32_t lifetime, int32_t screen_time,
                                      bool default_font) {
  std::string ic = get_icon_name(icon);
  std::string id = "";

  if (icon.find('|') != std::string::npos) {
    id = get_screen_id(icon);
  }

  JsonDocument doc;
  if (deserializeJson(doc, ic) || !doc.is<JsonArray>()) {
    return;
  }
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 64) {
    return;
  }

  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_RAINBOW_BITMAP_SMALL, id);

  screen->text = text;
  screen->icon_name = id;
  screen->mode = MODE_RAINBOW_BITMAP_SMALL;
  screen->default_font = default_font;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }

  if (screen->sbitmap == NULL) {
    screen->sbitmap = new Color[64]();
  }

  // extract the values
  uint16_t i = 0;
  for (JsonVariant v : array) {
    uint16_t buf = v.as<int>();

    unsigned char b = (((buf) & 0x001F) << 3);
    unsigned char g = (((buf) & 0x07E0) >> 3);  // Fixed: shift >> 5 and << 2
    unsigned char r = (((buf) & 0xF800) >> 8);  // shift >> 11 and << 3
    Color c = Color(r, g, b);

    screen->sbitmap[i++] = c;
  }

  if (id == "") {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap small", (uint8_t) screen->mode);
    }
    ESP_LOGD(TAG, "Small bitmap rainbow screen: text: %s lifetime: %d screen_time: %d", text.c_str(), (int) lifetime,
             (int) screen_time);
  } else {
    for (auto *t : on_add_screen_triggers_) {
      t->process("bitmap small: " + id, (uint8_t) screen->mode);
    }
    ESP_LOGD(TAG, "Small bitmap rainbow screen: id: %s text: %s lifetime: %d screen_time: %d", id.c_str(), text.c_str(),
             (int) lifetime, (int) screen_time);
  }
  screen->status();
}

std::string trim(std::string const &s) {
  auto const first{s.find_first_not_of(' ')};
  if (first == std::string::npos)
    return {};
  auto const last{s.find_last_not_of(' ')};
  return s.substr(first, (last - first + 1));
}

void PixelClock::bitmap_stack(std::string icons, int32_t lifetime, int32_t screen_time) {
  icons.erase(remove(icons.begin(), icons.end(), ' '), icons.end());

  std::string ic = get_icon_name(icons);
  std::string id = "";

  if (icons.find('|') != std::string::npos) {
    id = get_screen_id(icons);
  }

  if (ic.find_first_not_of(',') == std::string::npos) {
    ESP_LOGW(TAG, "Bitmap stack: icons list [%s] empty", ic.c_str());
    return;
  }

  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_BITMAP_STACK_SCREEN);
  if (screen->sbitmap == NULL) {
    screen->sbitmap = new Color[64];
  }

  uint8_t count = 0;
  uint8_t real_count = 0;
  size_t start = 0;
  while (start < ic.length() && count < 64) {
    size_t end = ic.find(',', start);
    std::string token = trim(ic.substr(start, end - start));
    start = (end == std::string::npos) ? ic.length() : end + 1;

    if (token.empty()) {
      continue;
    }
    count++;

    uint8_t icon = this->find_icon(token);
    if (icon == MAXICONS) {
      ESP_LOGW(TAG, "Icon %s not found => skip", token.c_str());
      for (auto *t : on_icon_error_triggers_) {
        t->process(token);
      }
      continue;
    }
    screen->sbitmap[real_count] = Color(127, 255, icon, 5);  // int16_t 32767 = uint8_t(127,255)
    real_count++;
  }

  if (real_count == 0) {
    delete[] screen->sbitmap;
    screen->sbitmap = nullptr;

    ESP_LOGW(TAG, "Bitmap stack: icons list [%s] does not contain any known icons.", ic.c_str());
    return;
  }

  screen->icon = real_count;
  screen->mode = MODE_BITMAP_STACK_SCREEN;
  screen->icon_name = id;
  screen->text = ic;
  screen->progress =
      (id == "two") ? 1 : 0;  // 0 - one side scroll (right to left), 1 - two side (outside to center) if supported
  screen->default_font = false;
  screen->calc_scroll_time(screen->icon, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->text, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Bitmap stack: has %d icons from: [%s] screen_time: %d", screen->icon, icons.c_str(),
           (int) screen_time);
  screen->status();
}
#endif

#ifdef USE_ESP8266
void PixelClock::bitmap_screen(std::string text, int32_t lifetime, int32_t screen_time) {
  ESP_LOGW(TAG, "Bitmap screen is not available on ESP8266");
}
void PixelClock::bitmap_small(std::string i, std::string t, int32_t l, int32_t s, bool f, int32_t r, int32_t g,
                              int32_t b) {
  ESP_LOGW(TAG, "Bitmap small is not available on ESP8266");
}
void PixelClock::rainbow_bitmap_small(std::string i, std::string t, int32_t l, int32_t s, bool f) {
  ESP_LOGW(TAG, "Bitmap small_rainbow is not available on ESP8266");
}
void PixelClock::bitmap_stack(std::string i, int32_t l, int32_t s) {
  ESP_LOGW(TAG, "Bitmap stack is not available on ESP8266");
}
#endif

uint8_t PixelClock::find_icon(const std::string &name) {
  if (name == "blank") {
    return BLANKICON;
  }
  if (name == "solid") {
    return SOLIDICON;
  }
  if (name == "calendar") {
    return CALENDARICON;
  }

  for (uint8_t i = 0; i < this->icon_count; i++) {
    if (this->icons[i]->name == name) {
      ESP_LOGD(TAG, "Icon: %s found id: %d", name.c_str(), i);
      return i;
    }
  }

  ESP_LOGD(TAG, "Icon: %s not found", name.c_str());
  return MAXICONS;
}

uint8_t PixelClock::find_icon_checked_(const std::string &name) {
  uint8_t icon = this->find_icon(name);
  if (icon == MAXICONS) {
    ESP_LOGW(TAG, "Icon %s not found => default: 0", name.c_str());
    for (auto *t : this->on_icon_error_triggers_) {
      t->process(name);
    }
    return 0;
  }
  return icon;
}

uint8_t PixelClock::find_icon_in_queue(const std::string &name) {
  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->icon_name == name) {
      ESP_LOGD(TAG, "Find icon in queue: icon: %s at position %d", name.c_str(), i);
      return i;
    }
  }
  ESP_LOGW(TAG, "Find icon in queue: icon: %s not found", name.c_str());
  return MAXICONS;
}

#ifdef PIXEL_CLOCK_GAUGE

#ifndef USE_ESP8266
void PixelClock::color_gauge(std::string text) {
  ESP_LOGD(TAG, "Color gauge: %s", text.c_str());
  JsonDocument doc;
  deserializeJson(doc, text);
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 8) {
    return;
  }
  uint8_t i = 0;
  for (JsonVariant v : array) {
    uint16_t buf = v.as<int>();

    unsigned char b = (((buf) & 0x001F) << 3);
    unsigned char g = (((buf) & 0x07E0) >> 3);  // Fixed: shift >> 5 and << 2
    unsigned char r = (((buf) & 0xF800) >> 8);  // shift >> 11 and << 3
    Color c = Color(r, g, b);
    this->cgauge[i++] = c;
    this->display_gauge = true;
  }
}

void PixelClock::show_gauge(int32_t percent, int32_t r, int32_t g, int32_t b, int32_t bg_r, int32_t bg_g,
                            int32_t bg_b) {
  if (percent <= 100) {
    Color c = Color(r, g, b);
    Color bgc = Color(bg_r, bg_g, bg_b);
    for (uint8_t i = 0; i < 8; i++) {
      if (percent > i * 12.5) {
        this->cgauge[7 - i] = c;
      } else {
        this->cgauge[7 - i] = bgc;
      }
    }
    this->display_gauge = true;
    ESP_LOGD(TAG, "Show gauge 2 color %d", int(round(percent)));
  }
}
#else
void PixelClock::show_gauge(int32_t percent, int32_t r, int32_t g, int32_t b, int32_t bg_r, int32_t bg_g,
                            int32_t bg_b) {
  this->display_gauge = false;
  if (percent <= 100) {
    this->gauge_color = Color(r, g, b);
    this->gauge_bgcolor = Color(bg_r, bg_g, bg_b);
    this->display_gauge = true;
    this->gauge_value = (uint8_t) (100 - percent) * 7 / 100;
  }
  ESP_LOGD(TAG, "Show gauge 2 color %d", int(round(percent)));
}
#endif

#ifdef USE_ESP8266
void PixelClock::draw_gauge() {
  if (this->display_gauge) {
    this->display->line(0, 7, 0, 0, this->gauge_bgcolor);
    this->display->line(1, 7, 1, 0, esphome::display::COLOR_OFF);
    this->display->line(0, 7, 0, this->gauge_value, this->gauge_color);
  }
}
#else
void PixelClock::draw_gauge() {
  if (this->display_gauge) {
    for (uint8_t y = 0; y < 8; y++) {
      this->display->draw_pixel_at(0, y, this->cgauge[y]);
    }
    this->display->line(1, 7, 1, 0, esphome::display::COLOR_OFF);
  }
}
#endif

void PixelClock::hide_gauge() {
  this->display_gauge = false;
  ESP_LOGD(TAG, "Hide gauge");
}

#endif  // PIXEL_CLOCK_GAUGE

void PixelClock::setup() {
#if defined(USE_API_SERVICES) || defined(USE_API_USER_DEFINED_ACTIONS)
  ESP_LOGD(TAG, "Setting up services");

  register_service(&PixelClock::get_status, "get_status");
  register_service(&PixelClock::set_display_on, "display_on");
  register_service(&PixelClock::set_display_off, "display_off");
  register_service(&PixelClock::hold_screen, "hold_screen", {"time"});

  register_service(&PixelClock::show_alarm, "show_alarm", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_alarm, "hide_alarm");
#ifdef PIXEL_CLOCK_RCINDICATOR
  register_service(&PixelClock::show_rcindicator, "show_rcindicator", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_rcindicator, "hide_rcindicator");
#endif
#ifdef PIXEL_CLOCK_RBINDICATOR
  register_service(&PixelClock::show_rindicator, "show_rindicator", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_rindicator, "hide_rindicator");
#endif
#ifdef PIXEL_CLOCK_LTINDICATOR
  register_service(&PixelClock::show_ltindicator, "show_ltindicator", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_ltindicator, "hide_ltindicator");
#endif
#ifdef PIXEL_CLOCK_LCINDICATOR
  register_service(&PixelClock::show_lcindicator, "show_lcindicator", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_lcindicator, "hide_lcindicator");
#endif
#ifdef PIXEL_CLOCK_LBINDICATOR
  register_service(&PixelClock::show_lindicator, "show_lindicator", {"r", "g", "b", "size"});
  register_service(&PixelClock::hide_lindicator, "hide_lindicator");
#endif
#ifdef PIXEL_CLOCK_ICINDICATOR
  register_service(&PixelClock::show_icon_indicator, "show_icon_indicator", {"r", "g", "b", "size", "pos", "height"});
  register_service(&PixelClock::hide_icon_indicator, "hide_icon_indicator");
#endif
#ifdef PIXEL_CLOCK_GAUGE
  register_service(&PixelClock::show_gauge, "show_gauge", {"percent", "r", "g", "b", "bg_r", "bg_g", "bg_b"});
  register_service(&PixelClock::hide_gauge, "hide_gauge");
#ifndef USE_ESP8266
  register_service(&PixelClock::color_gauge, "color_gauge", {"colors"});
#endif
#endif

  register_service(&PixelClock::set_today_color, "set_today_color", {"r", "g", "b"});
  register_service(&PixelClock::set_weekday_color, "set_weekday_color", {"r", "g", "b"});
  register_service(&PixelClock::set_clock_color, "set_clock_color", {"r", "g", "b"});
  register_service(&PixelClock::set_text_color, "set_text_color", {"r", "g", "b"});
  register_service(&PixelClock::set_infotext_color, "set_infotext_color",
                   {"left_r", "left_g", "left_b", "right_r", "right_g", "right_b", "default_font", "y_offset"});
  register_service(&PixelClock::expand_icon_to_9, "expand_icon_to_9", {"mode"});

  register_service(&PixelClock::set_solid_color, "set_solid_color", {"r", "g", "b"});
  register_service(&PixelClock::set_calendar_color, "set_calendar_color", {"r", "g", "b"});

  register_service(&PixelClock::set_night_mode_on, "night_mode_on");
  register_service(&PixelClock::set_night_mode_off, "night_mode_off");

  register_service(&PixelClock::set_weekday_accent_on, "weekday_accent_on");
  register_service(&PixelClock::set_weekday_accent_off, "weekday_accent_off");

  register_service(&PixelClock::del_screen, "del_screen", {"icon_name", "mode"});
  register_service(&PixelClock::force_screen, "force_screen", {"icon_name", "mode"});

  register_service(&PixelClock::full_screen, "full_screen", {"icon_name", "lifetime", "screen_time"});
  register_service(&PixelClock::icon_screen, "icon_screen",
                   {"icon_name", "text", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::alert_screen, "alert_screen",
                   {"icon_name", "text", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::rainbow_alert_screen, "rainbow_alert_screen",
                   {"icon_name", "text", "screen_time", "default_font"});
  register_service(&PixelClock::icon_clock, "icon_clock",
                   {"icon_name", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::icon_date, "icon_date",
                   {"icon_name", "lifetime", "screen_time", "default_font", "r", "g", "b"});
#ifdef USE_GRAPH
  register_service(&PixelClock::graph_screen, "graph_screen", {"lifetime", "screen_time"});
  register_service(&PixelClock::icon_graph_screen, "icon_graph_screen", {"icon_name", "lifetime", "screen_time"});
#endif
  register_service(&PixelClock::rainbow_icon_screen, "rainbow_icon_screen",
                   {"icon_name", "text", "lifetime", "screen_time", "default_font"});

  register_service(&PixelClock::icon_text_screen, "icon_text_screen",
                   {"icon_name", "text", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::rainbow_icon_text_screen, "rainbow_icon_text_screen",
                   {"icon_name", "text", "lifetime", "screen_time", "default_font"});

  register_service(&PixelClock::text_screen, "text_screen",
                   {"text", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::rainbow_text_screen, "rainbow_text_screen",
                   {"text", "lifetime", "screen_time", "default_font"});
  register_service(&PixelClock::alert_text_screen, "alert_text_screen",
                   {"text", "screen_time", "default_font", "r", "g", "b"});

  register_service(&PixelClock::clock_screen, "clock_screen",
                   {"lifetime", "screen_time", "default_font", "r", "g", "b"});

  register_service(&PixelClock::rainbow_clock_screen, "rainbow_clock_screen",
                   {"lifetime", "screen_time", "default_font"});

  register_service(&PixelClock::date_screen, "date_screen", {"lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::rainbow_date_screen, "rainbow_date_screen",
                   {"lifetime", "screen_time", "default_font"});

  register_service(&PixelClock::blank_screen, "blank_screen", {"lifetime", "screen_time"});
  register_service(&PixelClock::color_screen, "color_screen", {"lifetime", "screen_time", "r", "g", "b"});

  register_service(&PixelClock::set_brightness, "brightness", {"value"});
#ifndef USE_ESP8266
  register_service(&PixelClock::bitmap_screen, "bitmap_screen", {"icon", "lifetime", "screen_time"});
  register_service(&PixelClock::bitmap_small, "bitmap_small",
                   {"icon", "text", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::rainbow_bitmap_small, "rainbow_bitmap_small",
                   {"icon", "text", "lifetime", "screen_time", "default_font"});
  register_service(&PixelClock::bitmap_stack, "bitmap_stack", {"icons", "lifetime", "screen_time"});
#endif

#ifdef PIXEL_CLOCK_USE_FIRE_PLUGIN
  register_service(&PixelClock::fire_screen, "fire_screen", {"lifetime", "screen_time"});
#endif

#ifdef PIXEL_CLOCK_USE_TIMER
  register_service(&PixelClock::timer_screen, "timer_screen",
                   {"icon_name", "lifetime", "hold", "screen_time", "default_font", "show_progress", "r", "g", "b"});
#endif

#ifdef PIXEL_CLOCK_ADV_CLOCK
  register_service(&PixelClock::set_clock_infotext_color, "set_clock_infotext_color",
                   {"left_r", "left_g", "left_b", "right_r", "right_g", "right_b", "default_font", "y_offset"});
  register_service(&PixelClock::set_date_infotext_color, "set_date_infotext_color",
                   {"left_r", "left_g", "left_b", "right_r", "right_g", "right_b", "default_font", "y_offset"});
  register_service(&PixelClock::set_adv_clock_color, "set_adv_clock_color",
                   {"hr", "hg", "hb", "mr", "mg", "mb", "sr", "sg", "sb"});
#endif

  register_service(&PixelClock::text_screen_progress, "text_screen_progress",
                   {"text", "value", "progress", "lifetime", "screen_time", "default_font", "value_color_as_progress",
                    "r", "g", "b"});
  register_service(&PixelClock::icon_screen_progress, "icon_screen_progress",
                   {"icon_name", "text", "progress", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::set_progressbar_color, "set_progressbar_color",
                   {"icon_name", "mode", "r", "g", "b", "bg_r", "bg_g", "bg_b"});

  register_service(&PixelClock::icon_prognosis_screen, "icon_prognosis_screen",
                   {"icon_name", "text", "prognosis", "lifetime", "screen_time", "default_font"});
  register_service(&PixelClock::icon_prognosis_screen_rgb, "icon_prognosis_screen_rgb",
                   {"icon_name", "text", "prognosis", "lifetime", "screen_time", "default_font", "r", "g", "b"});
  register_service(&PixelClock::prognosis_shift, "prognosis_shift", {"icon_name", "shift_time", "r", "g", "b"});

#endif  // #if defined(USE_API_SERVICES) || defined(USE_API_USER_DEFINED_ACTIONS)

  ESP_LOGD(TAG, "Setup and running!");
}

void PixelClock::get_status() {
  auto now = this->clock->now();
  char screen_buf[24];
  if (this->screen_pointer != MAXQUEUE) {
    snprintf(screen_buf, sizeof(screen_buf), "%d (mode: %d)", this->screen_pointer,
             this->queue[this->screen_pointer]->mode);
  } else {
    snprintf(screen_buf, sizeof(screen_buf), "MAX");
  }
  ESP_LOGI(TAG,
           "Status:\n"
           "  Time: %02d.%02d.%d %02d:%02d\n"
           "  Formats: %s, %s\n"
           "  Week start: %s\n"
           "  Display: %s\n"
           "  Brightness: %d/255\n"
           "  Screen: %s\n"
           "  Night mode: %s\n"
           "  Weekday accent: %s\n"
           "  Replace time/date: %s",
           now.day_of_month, now.month, now.year, now.hour, now.minute, PIXEL_CLOCK_DATE_FORMAT,
           PIXEL_CLOCK_TIME_FORMAT, PIXEL_CLOCK_WEEK_START ? LOG_STR_LITERAL("Monday") : LOG_STR_LITERAL("Sunday"),
           ONOFF(this->show_display), this->brightness_, screen_buf, ONOFF(this->night_mode),
           ONOFF(this->weekday_accent), ONOFF(this->replace_time_date_active));

  this->queue_status();
}

void PixelClock::queue_status() {
  uint8_t empty = 0;
  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode != MODE_EMPTY)
      this->queue[i]->status();
    else
      empty++;
  }
  if (empty > 0) {
    ESP_LOGI(TAG, "Queue: %d empty slots", empty);
  }
}

void PixelClock::set_clock_color(int32_t r, int32_t g, int32_t b) {
  this->clock_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);

  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == MODE_CLOCK || this->queue[i]->mode == MODE_DATE ||
        this->queue[i]->mode == MODE_ICON_CLOCK || this->queue[i]->mode == MODE_ICON_DATE) {
      this->queue[i]->text_color = this->clock_color;
    }
  }
  ESP_LOGD(TAG, "Set default clock color r: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

void PixelClock::set_text_color(int32_t r, int32_t g, int32_t b) {
  this->text_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  ESP_LOGD(TAG, "Set default text color r: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

void PixelClock::set_infotext_color(int32_t lr, int32_t lg, int32_t lb, int32_t rr, int32_t rg, int32_t rb, bool df,
                                    int32_t y_offset) {
  this->info_lcolor = Color((uint8_t) lr, (uint8_t) lg, (uint8_t) lb);
  this->info_rcolor = Color((uint8_t) rr, (uint8_t) rg, (uint8_t) rb);
  this->info_font = df;
  this->info_y_offset = y_offset;
  ESP_LOGD(TAG, "Set info text color left: r: %d g: %d b: %d right: r: %d g: %d b: %d y_offset %d", (int) lr, (int) lg,
           (int) lb, (int) rr, (int) rg, (int) rb, (int) y_offset);
#ifdef PIXEL_CLOCK_ADV_CLOCK
  this->set_clock_infotext_color(lr, lg, lb, rr, rg, rb, df, y_offset);
  this->set_date_infotext_color(lr, lg, lb, rr, rg, rb, df, y_offset);
#endif
}

void PixelClock::set_solid_color(int32_t r, int32_t g, int32_t b) {
  this->solid_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  ESP_LOGD(TAG, "Set solid icon color r: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

void PixelClock::set_calendar_color(int32_t r, int32_t g, int32_t b) {
  this->calendar_color = Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  ESP_LOGD(TAG, "Set calendar icon color r: %d g: %d b: %d", (int) r, (int) g, (int) b);
}

void PixelClock::update()  // called from polling component
{
  if (!this->is_running) {
    if (this->clock->now().is_valid()) {
      ESP_LOGD(TAG, "Time sync => start running");

      this->is_running = true;

      for (auto *t : on_start_running_triggers_) {
        ESP_LOGD(TAG, "on_start_running_triggers");
        t->process();
      }
    }
  }
}

void PixelClock::force_screen(std::string icon_name, int32_t mode) {
  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == mode) {
      bool force = true;
      if ((mode == MODE_ICON_SCREEN) || (mode == MODE_ICON_CLOCK) || (mode == MODE_ICON_DATE) ||
          (mode == MODE_FULL_SCREEN) || (mode == MODE_RAINBOW_ICON) || (mode == MODE_ICON_PROGRESS) ||
          (mode == MODE_ICON_TEXT_SCREEN) || (mode == MODE_RAINBOW_ICON_TEXT_SCREEN) || (mode == MODE_TEXT_PROGRESS) ||
#ifdef PIXEL_CLOCK_ADV_BITMAP
          (mode == MODE_BITMAP_SCREEN) ||
#endif
#ifdef PIXEL_CLOCK_USE_TIMER
          (mode == MODE_TIMER_SCREEN) ||
#endif
          (mode == MODE_PROGNOSIS_SCREEN)) {
        if (this->queue[i]->icon_name != icon_name) {
          force = false;
        }
      }
      // Will allow force any screen [andrewjswan].
      if (force) {
        ESP_LOGD(TAG, "Force screen: found position: %d", i);
        this->next_action_time = this->get_tick();
        this->queue[i]->last_time = 0.0;
        if (this->queue[i]->endtime < this->next_action_time + this->queue[i]->screen_time_) {
          this->queue[i]->endtime = this->next_action_time + this->queue[i]->screen_time_;
        }
        ESP_LOGW(TAG, "Force screen: icon %s in mode %d", icon_name.c_str(), (int) mode);
      }
    }
  }
}

uint8_t PixelClock::find_oldest_queue_element() {
  uint8_t hit = MAXQUEUE;
  float last_time = this->get_tick();
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == MODE_EMPTY) {
      continue;
    }

    if (this->night_mode && !this->queue[i]->is_allowed_in_night_mode()) {
      continue;
    }

    if ((this->queue[i]->endtime > this->get_tick()) && (this->queue[i]->last_time < last_time)) {
      hit = i;
      last_time = this->queue[i]->last_time;
    }
  }

  uint8_t queue_count = this->queue_count();
  if (hit != MAXQUEUE) {
    ESP_LOGD(TAG, "Oldest queue element is: %d/%d", hit, queue_count);
  } else if (queue_count > 0) {
    // Fallback: no slot passed the endtime/last_time check above (e.g. all
    // eligible screens just expired in this tick). Previously this forced
    // hit = 0, even if slot 0 was MODE_EMPTY or filtered out by night_mode -
    // that showed up as an "empty" screen. Scan for the first slot that is
    // actually eligible instead.
    for (size_t i = 0; i < MAXQUEUE; i++) {
      if (this->queue[i]->mode == MODE_EMPTY) {
        continue;
      }

      if (this->night_mode && !this->queue[i]->is_allowed_in_night_mode()) {
        continue;
      }

      hit = i;
      break;
    }

    ESP_LOGD(TAG, "Oldest queue element fallback: %d/%d", hit, queue_count);
  } else {
    // Queue is really empty
  }

  // hit can still be MAXQUEUE here (queue genuinely empty, or every
  // remaining slot got filtered out by night_mode). queue[] only has
  // MAXQUEUE elements (indices 0..MAXQUEUE-1), so queue[MAXQUEUE] is an
  // out-of-bounds access - this used to run unconditionally below and is
  // the most likely cause of the sporadic memory corruption / stuck queue.
  if (hit != MAXQUEUE) {
    this->queue[hit]->status();
  }

  return hit;
}

uint8_t PixelClock::find_last_clock() {
  uint8_t hit = MAXQUEUE;
  if (PIXEL_CLOCK_CLOCK_INTERVAL > 0) {
    float ts = this->get_tick();
    for (size_t i = 0; i < MAXQUEUE; i++) {
      if (this->night_mode && !this->queue[i]->is_allowed_in_night_mode()) {
        continue;
      }

      if ((this->queue[i]->mode == MODE_CLOCK) || (this->queue[i]->mode == MODE_RAINBOW_CLOCK) ||
          (this->queue[i]->mode == MODE_ICON_CLOCK)) {
        if (ts > (this->queue[i]->last_time + PIXEL_CLOCK_CLOCK_INTERVAL * 1000.0)) {
          hit = i;
        }
        break;
      }
    }
    if (hit != MAXQUEUE) {
      ESP_LOGD(TAG, "Forced clock interval");
    }
  }
  return hit;
}

void PixelClock::remove_expired_queue_element() {
  if (this->clock->now().is_valid()) {
    float ts =
        this->get_tick() + static_cast<float>(PIXEL_CLOCK_SCROLL_INTERVAL);  // Force remove expired queue element

    for (size_t i = 0; i < MAXQUEUE; i++) {
      if ((this->queue[i]->endtime > 0.0) && (this->queue[i]->endtime < ts)) {
        this->queue[i]->endtime = 0.0;
        if (this->queue[i]->mode != MODE_EMPTY) {
          ESP_LOGD(TAG, "Remove expired queue element: slot %d: mode: %d icon_name: %s text: %s", i,
                   this->queue[i]->mode, this->queue[i]->icon_name.c_str(), this->queue[i]->text.c_str());
          if (!on_expired_screen_triggers_.empty()) {
            std::string infotext = this->queue[i]->get_infotext();
            for (auto *t : on_expired_screen_triggers_) {
              t->process(this->queue[i]->icon_name, infotext);
            }
          }
        }
        this->queue[i]->reset();
      }
    }
  }
}

uint8_t PixelClock::queue_count() {
  float ts = this->get_tick();
  uint8_t c = 0;
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == MODE_EMPTY) {
      continue;
    }

    if (this->night_mode && !this->queue[i]->is_allowed_in_night_mode()) {
      continue;
    }

    if (this->queue[i]->endtime > ts) {
      c++;
    }
  }

  return c;
}

// tick in milliseconds
float PixelClock::get_tick() {
#ifdef USE_ESP32
  struct timespec spec;
  clock_gettime(CLOCK_MONOTONIC, &spec);
  // tv_sec  - seconds
  // tv_nsec - nanoseconds
  return static_cast<float>(spec.tv_sec * 1000 + spec.tv_nsec / 1000000);
#else
  struct timeval tv;
  gettimeofday(&tv, NULL);
  // tv_sec  - seconds
  // tv_usec - microseconds
  return static_cast<float>(tv.tv_sec * 1000 + tv.tv_usec / 1000);
#endif
}

void PixelClock::tick_next_screen(float ts) {
  if (this->screen_pointer == MAXQUEUE) {
    return;
  }

  this->queue[this->screen_pointer]->last_time = ts;

#ifdef PIXEL_CLOCK_MULTICOLOR_TEXT
  if (this->text_for_draw.size() > 0) {
    std::vector<std::tuple<Color, std::string, uint16_t>>().swap(this->text_for_draw);
  }
#endif

  // todo nur bei animationen
  if (this->queue[this->screen_pointer]->mode == MODE_BITMAP_STACK_SCREEN &&
      this->queue[this->screen_pointer]->sbitmap != NULL) {
    for (uint8_t i = 0; i < this->queue[this->screen_pointer]->icon; i++) {
      uint8_t icon = this->queue[this->screen_pointer]->sbitmap[i].b;
      if (!is_pseudo_icon(icon)) {
        this->icons[icon]->get_animation()->set_frame(0);
      }
      this->queue[this->screen_pointer]->sbitmap[i] = Color(127, 255, icon, 5);
      this->queue[this->screen_pointer]->default_font = false;
    }
  } else if (this->queue[this->screen_pointer]->icon < this->icon_count) {
    this->icons[this->queue[this->screen_pointer]->icon]->get_animation()->set_frame(0);
  }
  this->next_action_time =
      this->queue[this->screen_pointer]->last_time + this->queue[this->screen_pointer]->screen_time_;
  // Todo switch for Triggers
  if (this->queue[this->screen_pointer]->mode == MODE_CLOCK) {
    for (auto *t : on_next_clock_triggers_) {
      t->process();
    }
  } else if (!on_next_screen_triggers_.empty()) {
    std::string infotext = this->queue[this->screen_pointer]->get_infotext();
    for (auto *t : on_next_screen_triggers_) {
      ESP_LOGD(TAG, "On next screen trigger");
      t->process(infotext, this->queue[this->screen_pointer]->text);
    }
  }
}

void PixelClock::tick() {
  if (millis() - this->last_rainbow_time >= PIXEL_CLOCK_RAINBOW_INTERVAL) {
    this->hue_++;
    this->rainbow_color = esphome::light::ESPHSVColor(this->hue_, 255, 240).to_rgb();
    this->last_rainbow_time = millis();
  }

  if (this->is_running && this->clock->now().is_valid()) {
    float ts = this->get_tick();

#ifdef PIXEL_CLOCK_USE_TIMER
    uint8_t hold_timer = MAXQUEUE;
    float earliest_hold_end = INFINITY;
    bool expired_shown = false;

    // Alert screens take visual priority over timer hold/focus
    bool alert_active = false;
    if (this->screen_pointer != MAXQUEUE && this->queue[this->screen_pointer]->endtime > ts) {
      uint8_t cur_mode = this->queue[this->screen_pointer]->mode;
      alert_active = (cur_mode == MODE_ALERT_SCREEN || cur_mode == MODE_RAINBOW_ALERT_SCREEN ||
                      cur_mode == MODE_ALERT_TEXT_SCREEN);
    }

    for (uint8_t i = 0; i < MAXQUEUE; i++) {
      if (this->queue[i]->mode != MODE_TIMER_SCREEN || this->queue[i]->endtime <= ts) {
        continue;
      }

      // Active countdown remaining time (excluding the 5000ms final 00:00 window)
      float rem_ms = (this->queue[i]->endtime - 5000.0f) - ts;
      if (rem_ms <= 0.0f) {
        expired_shown = true;
        // Fire on_timer_finished once and force screen to front for the remaining 5s (unless an alert is active)
        if (this->queue[i]->progressbar_color.w == 0) {
          this->queue[i]->progressbar_color.w = 1;
          this->queue[i]->screen_time_ = 5000.0f;
          for (auto *t : this->on_timer_finished_triggers_) {
            t->process(this->queue[i]->icon_name);
          }
          if (!alert_active) {
            this->force_screen(this->queue[i]->icon_name, MODE_TIMER_SCREEN);
          }
        }
        continue;
      }

      uint8_t hold_mode = this->queue[i]->progressbar_back_color.b;
      if ((hold_mode == 2 || (hold_mode == 1 && rem_ms <= 60000.0f)) && this->queue[i]->endtime < earliest_hold_end) {
        hold_timer = i;
        earliest_hold_end = this->queue[i]->endtime;
      }
    }

    if (!alert_active && !expired_shown && hold_timer != MAXQUEUE && this->screen_pointer != hold_timer) {
      this->queue[hold_timer]->screen_time_ = (this->queue[hold_timer]->endtime - 5000.0f) - ts;
      this->force_screen(this->queue[hold_timer]->icon_name, MODE_TIMER_SCREEN);
    }
#endif

    if (millis() - this->last_scroll_time >= PIXEL_CLOCK_SCROLL_INTERVAL) {
      this->scroll_step++;
      this->last_scroll_time = millis();
      if (this->screen_pointer != MAXQUEUE && this->scroll_step > this->queue[this->screen_pointer]->scroll_reset) {
        this->scroll_step = 0;
      }
    }

    if (ts > this->next_action_time) {
      this->remove_expired_queue_element();
      this->screen_pointer = this->find_last_clock();
      this->scroll_step = 0;
      this->ticks_ = 0;
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
      this->vertical_scroll = false;
#endif

      if (this->screen_pointer == MAXQUEUE) {
        this->screen_pointer = find_oldest_queue_element();
      }

      if (this->screen_pointer != MAXQUEUE) {
        tick_next_screen(ts);
      } else {
        this->next_action_time = ts + 15000;  // come back in 15 Seconds
        for (auto *t : on_empty_queue_triggers_) {
          ESP_LOGD(TAG, "On empty queue trigger");
          t->process();
        }
        // check if automation has enqueued a new element
        this->screen_pointer = find_oldest_queue_element();
        if (this->screen_pointer != MAXQUEUE) {
          tick_next_screen(ts);
        }
      }
    }

    // blend handling
#ifdef PIXEL_CLOCK_BLEND_STEPS
    if ((this->ticks_ <= PIXEL_CLOCK_BLEND_STEPS) && (this->brightness_ >= 50) && (this->queue_count() > 1)) {
      uint8_t b = this->brightness_;
      uint8_t current_step =
          ((b - 50) / 205) * (PIXEL_CLOCK_BLEND_STEPS - PIXEL_CLOCK_BLEND_STEPS / 2) + PIXEL_CLOCK_BLEND_STEPS / 2;
      if (this->ticks_ <= current_step) {
        float br = std::lerp(0, (float) b / 255, (float) this->ticks_ / current_step);
        // Apply per-channel color correction multipliers while scaling brightness
        this->display->get_light()->set_correction(br * PIXEL_CLOCK_COLOR_CORRECT_R, br * PIXEL_CLOCK_COLOR_CORRECT_G,
                                                   br * PIXEL_CLOCK_COLOR_CORRECT_B);
      }
    } else
#endif
    {
      if (this->brightness_ != this->target_brightness_) {
        this->brightness_ = this->brightness_ + (this->target_brightness_ < this->brightness_ ? -1 : 1);
        float br = (float) this->brightness_ / (float) 255;
        // Apply per-channel color correction multipliers while scaling brightness
        this->display->get_light()->set_correction(br * PIXEL_CLOCK_COLOR_CORRECT_R, br * PIXEL_CLOCK_COLOR_CORRECT_G,
                                                   br * PIXEL_CLOCK_COLOR_CORRECT_B);
      }
    }
    this->ticks_++;
  } else {
#ifdef USE_ESP32
#ifdef PIXEL_CLOCK_ADV_BOOT
    if (this->boot_logo != NULL) {
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_0 || defined PIXEL_CLOCK_ADV_BOOT_MODE_2 || \
    defined PIXEL_CLOCK_ADV_BOOT_MODE_4 || defined PIXEL_CLOCK_ADV_BOOT_MODE_6 || defined PIXEL_CLOCK_ADV_BOOT_MODE_7
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_6 || defined PIXEL_CLOCK_ADV_BOOT_MODE_7
      if (this->boot_anim % 8 == 0)
#endif
        for (uint8_t x = 0; x < 32; x++) {
          for (uint8_t y = 0; y < 8; y++) {
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_0
            this->display->draw_pixel_at(x, y, this->boot_logo[x + y * 32]);
#else
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_2 || defined PIXEL_CLOCK_ADV_BOOT_MODE_4
          if (this->boot_logo[x + y * 32] == 1) {
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_2
            this->display->draw_pixel_at(x, y, Color(C_RED, C_GREEN, C_BLUE));
#else
            this->display->draw_pixel_at(x, y, this->rainbow_color);
#endif
          }
#endif
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_6 || defined PIXEL_CLOCK_ADV_BOOT_MODE_7
          if (CHECK_BIT(this->boot_logo[x + y * 32], ((this->boot_anim % 64) / 8))) {
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_6
            this->display->draw_pixel_at(x, y, Color(C_RED, C_GREEN, C_BLUE));
#else
            this->display->draw_pixel_at(x, y, this->rainbow_color);
#endif
          }
#endif
#endif
          }
        }
#endif
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_1 || defined PIXEL_CLOCK_ADV_BOOT_MODE_3 || defined PIXEL_CLOCK_ADV_BOOT_MODE_5
      if (this->boot_anim % 8 == 0) {
        uint8_t w = (2 + (uint8_t) (32 / 16) * (this->boot_anim * 2 / 16)) % 32;
        uint8_t l = 16 - w / 2;
        uint8_t r = 15 + w / 2;
        for (uint8_t y = 0; y < 8; y++) {
#if defined PIXEL_CLOCK_ADV_BOOT_MODE_3 || defined PIXEL_CLOCK_ADV_BOOT_MODE_5
          if (this->boot_logo[l + y * 32] == 1) {
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_3
            this->display->draw_pixel_at(l, y, Color(C_RED, C_GREEN, C_BLUE));
#else
            this->display->draw_pixel_at(l, y, this->rainbow_color);
#endif
          }
          if (this->boot_logo[r + y * 32] == 1) {
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_3
            this->display->draw_pixel_at(r, y, Color(C_RED, C_GREEN, C_BLUE));
#else
            this->display->draw_pixel_at(r, y, this->rainbow_color);
#endif
          }
#endif
#ifdef PIXEL_CLOCK_ADV_BOOT_MODE_1
          this->display->draw_pixel_at(l, y, this->boot_logo[l + y * 32]);
          this->display->draw_pixel_at(r, y, this->boot_logo[r + y * 32]);
#endif
        }
      }
#endif
    }
#endif
#endif

#ifndef PIXEL_CLOCK_ADV_BOOT
    {
      uint8_t w = 2 + ((uint8_t) (32 / 16) * (this->boot_anim / 16)) % 32;
      uint8_t l = 32 / 2 - w / 2;
      this->display->rectangle(l, 2, w, 4, this->rainbow_color);
    }
#endif
    this->boot_anim++;
  }
}

void PixelClock::skip_screen() { this->next_action_time = this->get_tick() - 1000.0; }

void PixelClock::hold_screen(int32_t time) { this->next_action_time = this->get_tick() + time * 1000.0; }

void PixelClock::set_default_font(display::BaseFont *font) { this->default_font = font; }

void PixelClock::set_special_font(display::BaseFont *font) { this->special_font = font; }

void PixelClock::set_replace_time_date_active(bool b) {
  this->replace_time_date_active = b;
  ESP_LOGI(TAG, "Replace time/date: %s", ONOFF(b));
}

static std::vector<std::string> split_whitespace(const std::string &str) {
  std::vector<std::string> tokens;
  size_t start = 0;
  while (start < str.length()) {
    start = str.find_first_not_of(" \t\r\n", start);
    if (start == std::string::npos) {
      break;
    }
    size_t end = str.find_first_of(" \t\r\n", start);
    tokens.push_back(str.substr(start, end - start));
    start = (end == std::string::npos) ? str.length() : end + 1;
  }
  return tokens;
}

std::string PixelClock::replace_time_date(std::string time_date)  // Replace Time Date Strings / Trip5
{
  static const auto replacements = []() {
    std::vector<std::pair<std::string, std::string>> pairs;
    auto from_tokens = split_whitespace(PIXEL_CLOCK_REPLACE_TIME_DATE_FROM);
    auto to_tokens = split_whitespace(PIXEL_CLOCK_REPLACE_TIME_DATE_TO);
    size_t count = std::min(from_tokens.size(), to_tokens.size());
    pairs.reserve(count);
    for (size_t i = 0; i < count; i++) {
      if (!from_tokens[i].empty()) {
        pairs.emplace_back(std::move(from_tokens[i]), std::move(to_tokens[i]));
      }
    }
    return pairs;
  }();

  for (const auto &[from, to] : replacements) {
    size_t pos = 0;
    while ((pos = time_date.find(from, pos)) != std::string::npos) {
      time_date.replace(pos, from.length(), to);
      pos += to.length();
    }
  }
  return time_date;
}

void PixelClock::del_screen(std::string icon_name, int32_t mode) {
  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == mode) {
      bool force = true;
      std::string ic = get_icon_name(icon_name);
      std::string id = icon_name.find('|') != std::string::npos ? get_screen_id(icon_name) : ic;
      ESP_LOGD(TAG, "Del screen: %s -> icon: %s id: %s in position: %s mode: %d", icon_name.c_str(), ic.c_str(),
               id.c_str(), this->queue[i]->icon_name.c_str(), (int) mode);

      if ((mode == MODE_ICON_SCREEN) || (mode == MODE_ICON_CLOCK) || (mode == MODE_ICON_DATE) ||
          (mode == MODE_FULL_SCREEN) || (mode == MODE_RAINBOW_ICON) || (mode == MODE_ICON_PROGRESS) ||
          (mode == MODE_ICON_TEXT_SCREEN) || (mode == MODE_RAINBOW_ICON_TEXT_SCREEN) || (mode == MODE_TEXT_PROGRESS) ||
          (mode == MODE_BITMAP_SMALL) || (mode == MODE_RAINBOW_BITMAP_SMALL) ||
#ifdef PIXEL_CLOCK_ADV_BITMAP
          (mode == MODE_BITMAP_SCREEN) ||
#endif
#ifdef PIXEL_CLOCK_USE_TIMER
          (mode == MODE_TIMER_SCREEN) ||
#endif
          (mode == MODE_PROGNOSIS_SCREEN)) {
        if (this->string_has_ending(id, "*")) {
          std::string comparename = id.substr(0, id.length() - 1);

          if (this->queue[i]->icon_name.rfind(comparename, 0) != 0) {
            force = false;
          }
        } else if (this->queue[i]->icon_name != id) {
          force = false;
        }
      }

      if (force) {
        ESP_LOGW(TAG, "Del screen: slot %d deleted", i);
        this->queue[i]->reset();
        if (i == this->screen_pointer) {
          this->next_action_time = this->get_tick();
        }
      }
    }
  }
}

void PixelClock::alert_screen(std::string iconname, std::string text, int32_t screen_time, bool default_font, int32_t r,
                              int32_t g, int32_t b) {
  uint8_t icon = this->find_icon_checked_(iconname);
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_ALERT_SCREEN);

  screen->text = text;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ALERT_SCREEN;
  screen->icon_name = iconname;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  // time needed for scrolling
  screen->endtime = this->get_tick() + screen->screen_time_;
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Alert screen icon: %d iconname: %s text: %s screen_time: %d", icon, iconname.c_str(), text.c_str(),
           (int) screen_time);
  screen->status();

  force_screen(iconname, MODE_ALERT_SCREEN);
}

void PixelClock::rainbow_alert_screen(std::string iconname, std::string text, int32_t screen_time, bool default_font) {
  uint8_t icon = this->find_icon_checked_(iconname);
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_RAINBOW_ALERT_SCREEN);

  screen->text = text;
  screen->default_font = default_font;
  screen->mode = MODE_RAINBOW_ALERT_SCREEN;
  screen->icon_name = iconname;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  // time needed for scrolling
  screen->endtime = this->get_tick() + screen->screen_time_;
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Alert screen rainbow icon: %d iconname: %s text: %s screen_time: %d", icon, iconname.c_str(),
           text.c_str(), (int) screen_time);
  screen->status();

  force_screen(iconname, MODE_RAINBOW_ALERT_SCREEN);
}

void PixelClock::icon_screen(std::string iconname, std::string text, int32_t lifetime, int32_t screen_time,
                             bool default_font, int32_t r, int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_ICON_SCREEN, id);

  screen->text = text;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ICON_SCREEN;
  screen->icon_name = id;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }

  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon screen icon: %d iconname: %s text: %s lifetime: %d screen_time: %d", icon, iconname.c_str(),
           text.c_str(), (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::text_screen_progress(std::string text, std::string value, int32_t progress, int32_t lifetime,
                                      int32_t screen_time, bool default_font, bool value_color_as_progress, int32_t r,
                                      int32_t g, int32_t b) {
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_TEXT_PROGRESS, text);

  screen->icon_name = text;
  screen->text = value;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_TEXT_PROGRESS;
  screen->icon = value_color_as_progress;
  screen->progress = (progress > 100) ? 100 : (progress < -100) ? -100 : progress;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Text progress screen text: %s value: %s progress %d lifetime: %d screen_time: %d", text.c_str(),
           value.c_str(), (int) progress, (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::icon_screen_progress(std::string iconname, std::string text, int32_t progress, int32_t lifetime,
                                      int32_t screen_time, bool default_font, int32_t r, int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_ICON_PROGRESS, id);

  screen->text = text;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ICON_PROGRESS;
  screen->icon_name = id;
  screen->icon = icon;
  screen->progress = (progress > 100) ? 100 : (progress < -100) ? -100 : progress;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon progress screen icon: %d iconname: %s text: %s progress %d lifetime: %d screen_time: %d", icon,
           iconname.c_str(), text.c_str(), (int) progress, (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::set_progressbar_color(std::string iconname, int32_t mode, int32_t r, int32_t g, int32_t b,
                                       int32_t bg_r, int32_t bg_g, int32_t bg_b) {
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(mode, get_screen_id(iconname));

  screen->progressbar_color =
      (r + g + b == C_BLACK) ? esphome::display::COLOR_OFF : Color((uint8_t) r, (uint8_t) g, (uint8_t) b);
  screen->progressbar_back_color = (bg_r + bg_g + bg_b == C_BLACK)
                                       ? esphome::display::COLOR_OFF
                                       : Color((uint8_t) bg_r, (uint8_t) bg_g, (uint8_t) bg_b);

  ESP_LOGD(TAG,
           "Progress screen mode: %d iconname: %s color progressbar: r: %d g: %d b: %d background: r: %d g: %d b: %d",
           (int) mode, iconname.c_str(), (int) r, (int) g, (int) b, (int) bg_r, (int) bg_g, (int) bg_b);
  screen->status();
}

void PixelClock::icon_clock(std::string iconname, int32_t lifetime, int32_t screen_time, bool default_font, int32_t r,
                            int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_ICON_CLOCK, id);

  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ICON_CLOCK;
  screen->icon_name = id;
  screen->icon = icon;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon clock icon: %d iconname: %s lifetime: %d screen_time: %d", icon, iconname.c_str(), (int) lifetime,
           (int) screen_time);
  screen->status();
}

void PixelClock::icon_date(std::string iconname, int32_t lifetime, int32_t screen_time, bool default_font, int32_t r,
                           int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_ICON_DATE, id);

  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ICON_DATE;
  screen->icon_name = id;
  screen->icon = icon;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon date icon: %d iconname: %s lifetime: %d screen_time: %d", icon, iconname.c_str(), (int) lifetime,
           (int) screen_time);
  screen->status();
}

void PixelClock::rainbow_icon_screen(std::string iconname, std::string text, int32_t lifetime, int32_t screen_time,
                                     bool default_font) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_RAINBOW_ICON, id);

  screen->text = text;
  screen->default_font = default_font;
  screen->mode = MODE_RAINBOW_ICON;
  screen->icon_name = id;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Rainbow icon screen icon: %d iconname: %s text: %s lifetime: %d screen_time: %d", icon,
           iconname.c_str(), text.c_str(), (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::rainbow_clock_screen(int32_t lifetime, int32_t screen_time, bool default_font) {
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_RAINBOW_CLOCK);

  ESP_LOGD(TAG, "Rainbow clock screen lifetime: %d screen_time: %d", (int) lifetime, (int) screen_time);
  screen->mode = MODE_RAINBOW_CLOCK;
  screen->default_font = default_font;
  if (PIXEL_CLOCK_CLOCK_INTERVAL == 0 || (PIXEL_CLOCK_CLOCK_INTERVAL * 1000.0 > screen_time * 1000.0)) {
    screen->screen_time_ = screen_time * 1000.0;
  } else {
    screen->screen_time_ = PIXEL_CLOCK_CLOCK_INTERVAL * 1000.0 - 2000.0;
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  screen->status();
}

void PixelClock::rainbow_date_screen(int32_t lifetime, int32_t screen_time, bool default_font) {
  ESP_LOGD(TAG, "Rainbow date screen lifetime: %d screen_time: %d", (int) lifetime, (int) screen_time);
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_RAINBOW_DATE);

  screen->mode = MODE_RAINBOW_DATE;
  screen->default_font = default_font;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  screen->status();
}

void PixelClock::blank_screen(int32_t lifetime, int32_t showtime) {
  PixelClock_Queue *screen = this->find_free_queue_element();
  screen->mode = MODE_BLANK;
  screen->screen_time_ = showtime * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process("blank", (uint8_t) screen->mode);
  }
  screen->status();
}

void PixelClock::color_screen(int32_t lifetime, int32_t showtime, int32_t r, int32_t g, int32_t b) {
  PixelClock_Queue *screen = this->find_free_queue_element();
  screen->mode = MODE_COLOR;
  screen->screen_time_ = showtime * 1000.0;
  screen->text_color = Color(r, g, b);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process("color", (uint8_t) screen->mode);
  }
  screen->status();
}

void PixelClock::text_screen(std::string text, int32_t lifetime, int32_t screen_time, bool default_font, int32_t r,
                             int32_t g, int32_t b) {
  PixelClock_Queue *screen = this->find_free_queue_element();

  screen->text = text;
  screen->default_font = default_font;
  screen->text_color = Color(r, g, b);
  screen->mode = MODE_TEXT_SCREEN;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  ESP_LOGD(TAG, "Text screen: text: %s screen_time: %d", text.c_str(), (int) screen_time);
  screen->status();
}

void PixelClock::rainbow_text_screen(std::string text, int32_t lifetime, int32_t screen_time, bool default_font) {
  PixelClock_Queue *screen = this->find_free_queue_element();
  screen->text = text;
  screen->default_font = default_font;
  screen->mode = MODE_RAINBOW_TEXT;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  ESP_LOGD(TAG, "Rainbow text screen: text: %s screen_time: %d", text.c_str(), (int) screen_time);
  screen->status();
}

void PixelClock::alert_text_screen(std::string text, int32_t screen_time, bool default_font, int32_t r, int32_t g,
                                   int32_t b) {
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_ALERT_TEXT_SCREEN);

  screen->text = text;
  screen->default_font = default_font;
  screen->text_color = Color(r, g, b);
  screen->mode = MODE_ALERT_TEXT_SCREEN;
  screen->calc_scroll_time(text, screen_time);
  screen->endtime = this->get_tick() + screen->screen_time_;
  ESP_LOGD(TAG, "Alert text screen: text: %s screen_time: %d", text.c_str(), (int) screen_time);
  screen->status();

  force_screen("", MODE_ALERT_TEXT_SCREEN);
}

#ifdef PIXEL_CLOCK_USE_FIRE_PLUGIN
void PixelClock::fire_screen(int32_t lifetime, int32_t screen_time) {
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_FIRE);
  screen->mode = MODE_FIRE;
  screen->icon = 0;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  for (auto *t : on_add_screen_triggers_) {
    t->process("Fire", (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Fire screen: lifetime: %d screen_time:%d ", (int) lifetime, (int) screen_time);
  screen->status();
}
#endif

#ifdef PIXEL_CLOCK_USE_TIMER
void PixelClock::timer_screen(std::string iconname, int32_t lifetime, int32_t hold, int32_t screen_time,
                              bool default_font, bool show_progress, int32_t r, int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_TIMER_SCREEN, id);

  uint16_t dur = static_cast<uint16_t>(std::clamp<int32_t>(lifetime, 1, 65535));
  uint8_t hold_mode = static_cast<uint8_t>(std::clamp<int32_t>(hold, 0, 2));

  screen->text = "";
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_TIMER_SCREEN;
  screen->icon_name = id;
  screen->icon = icon;
  screen->screen_time_ = screen_time * 1000.0f;
  // Append 5000ms to endtime to hold "00:00" on display after countdown reaches zero
  screen->endtime = this->get_tick() + dur * 1000.0f + 5000.0f;

  // Pack timer metadata into existing Color fields (0 bytes extra RAM per queue slot):
  // progressbar_back_color: r = duration high byte, g = duration low byte, b = hold mode (0..2), w = show progress
  // (0/1)
  screen->progressbar_back_color = Color((dur >> 8) & 0xFF, dur & 0xFF, hold_mode, show_progress ? 1 : 0);

  // Initialize previous digits to avoid false flip-flop animation on first frame
  uint8_t init_left = (dur >= 3600) ? (dur / 3600) : (dur / 60);
  uint8_t init_right = (dur >= 3600) ? ((dur % 3600) / 60) : (dur % 60);
  // progressbar_color: r = prev left digits, g = prev right digits, b = flip-flop step, w = finished trigger fired flag
  screen->progressbar_color = Color(init_left, init_right, 0, 0);

#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif

  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Timer screen icon: %d iconname: %s duration: %u hold: %u screen_time: %d", icon, iconname.c_str(), dur,
           hold_mode, (int) screen_time);
  screen->status();

  if (hold_mode == 2) {
    screen->screen_time_ = dur * 1000.0f;
    this->force_screen(id, MODE_TIMER_SCREEN);
  }
}

void PixelClock::draw_timer(uint16_t rem_sec, esphome::display::BaseFont *font, Color color, int32_t xpos, int32_t ypos,
                            Color &state) {
  // Format as HH:MM when >= 1 hour (3600s), otherwise MM:SS
  uint8_t left = (rem_sec >= 3600) ? (rem_sec / 3600) : (rem_sec / 60);
  uint8_t right = (rem_sec >= 3600) ? ((rem_sec % 3600) / 60) : (rem_sec % 60);
  bool hide_sep = this->show_seconds && (rem_sec % 2 == 1) && (rem_sec > 0);

#ifdef PIXEL_CLOCK_FLIP_FLOP
  char left_buf[4];
  char right_buf[4];
  snprintf(left_buf, sizeof(left_buf), "%02d", left);
  snprintf(right_buf, sizeof(right_buf), "%02d", right);

  uint8_t w_left = this->GetTextWidth(font, "%s", left_buf);
  uint8_t w_sep = this->GetTextWidth(font, "%s", ":");
  uint8_t w_right = this->GetTextWidth(font, "%s", right_buf);
  int32_t x = xpos - (w_left + w_sep + w_right) / 2;

  uint8_t prev_left = state.r;
  uint8_t prev_right = state.g;
  uint8_t ystep = state.b;
  uint8_t y = ystep / PIXEL_CLOCK_FLIP_FLOP_SPEED;
  bool step = false;

  // Left pair (HH or MM)
  if (left != prev_left) {
    step = true;
    if (left / 10 != prev_left / 10) {
      this->display->printf(x, ypos + y - 8, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (left / 10));
      this->display->printf(x, ypos + y, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (prev_left / 10));
    } else {
      this->display->printf(x, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (left / 10));
    }
    uint8_t xstep = this->GetTextWidth(font, "%c", left_buf[1]);
    if (left % 10 != prev_left % 10) {
      this->display->printf(x + xstep, ypos + y - 8, font, color, display::TextAlign::BASELINE_LEFT, "%d",
                            (int) (left % 10));
      this->display->printf(x + xstep, ypos + y, font, color, display::TextAlign::BASELINE_LEFT, "%d",
                            (int) (prev_left % 10));
    } else {
      this->display->printf(x + xstep, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (left % 10));
    }
  } else {
    this->display->printf(x, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%s", left_buf);
  }
  x += w_left;

  // Colon separator
  if (!hide_sep) {
    this->display->printf(x, ypos, font, color, display::TextAlign::BASELINE_LEFT, ":");
  }
  x += w_sep;

  // Right pair (MM or SS)
  if (right != prev_right) {
    step = true;
    if (right / 10 != prev_right / 10) {
      this->display->printf(x, ypos + y - 8, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (right / 10));
      this->display->printf(x, ypos + y, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (prev_right / 10));
    } else {
      this->display->printf(x, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (right / 10));
    }
    uint8_t xstep = this->GetTextWidth(font, "%c", right_buf[1]);
    if (right % 10 != prev_right % 10) {
      this->display->printf(x + xstep, ypos + y - 8, font, color, display::TextAlign::BASELINE_LEFT, "%d",
                            (int) (right % 10));
      this->display->printf(x + xstep, ypos + y, font, color, display::TextAlign::BASELINE_LEFT, "%d",
                            (int) (prev_right % 10));
    } else {
      this->display->printf(x + xstep, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%d", (int) (right % 10));
    }
  } else {
    this->display->printf(x, ypos, font, color, display::TextAlign::BASELINE_LEFT, "%s", right_buf);
  }

  if (step) {
    ystep++;
    if (ystep >= 8 * PIXEL_CLOCK_FLIP_FLOP_SPEED) {
      state.r = left;
      state.g = right;
      state.b = 0;
    } else {
      state.b = ystep;
    }
  }
#else
  this->display->printf(xpos, ypos, font, color, display::TextAlign::BASELINE_CENTER,
                        hide_sep ? "%02d %02d" : "%02d:%02d", (int) left, (int) right);
#endif
}
#endif

void PixelClock::full_screen(std::string iconname, int32_t lifetime, int32_t screen_time) {
  uint8_t icon = this->find_icon_checked_(iconname);
  PixelClock_Queue *screen = this->find_icon_queue_element(icon);

  screen->mode = MODE_FULL_SCREEN;
  screen->icon = icon;
  screen->icon_name = iconname;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Full screen: icon: %d iconname: %s lifetime: %d screen_time:%d ", icon, iconname.c_str(),
           (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::clock_screen(int32_t lifetime, int32_t screen_time, bool default_font, int32_t r, int32_t g,
                              int32_t b) {
  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_CLOCK);
  screen->text_color = Color(r, g, b);
  ESP_LOGD(TAG, "Clock screen color lifetime: %d screen_time: %d red: %d green: %d blue: %d", (int) lifetime,
           (int) screen_time, (int) r, (int) g, (int) b);
  screen->mode = MODE_CLOCK;
  screen->default_font = default_font;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  screen->status();
}

void PixelClock::date_screen(int32_t lifetime, int32_t screen_time, bool default_font, int32_t r, int32_t g,
                             int32_t b) {
  ESP_LOGD(TAG, "Date screen lifetime: %d screen_time: %d red: %d green: %d blue: %d", (int) lifetime,
           (int) screen_time, (int) r, (int) g, (int) b);
  PixelClock_Queue *screen = this->find_free_queue_element();

  screen->text_color = Color(r, g, b);

  screen->mode = MODE_DATE;
  screen->default_font = default_font;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif
  screen->status();
}

void PixelClock::icon_text_screen(std::string iconname, std::string text, int32_t lifetime, int32_t screen_time,
                                  bool default_font, int32_t r, int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_ICON_TEXT_SCREEN, id);

  screen->text = text;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_ICON_TEXT_SCREEN;
  screen->icon_name = id;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon text screen icon: %d iconname: %s text: %s lifetime: %d screen_time: %d", icon, iconname.c_str(),
           text.c_str(), (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::rainbow_icon_text_screen(std::string iconname, std::string text, int32_t lifetime, int32_t screen_time,
                                          bool default_font) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_RAINBOW_ICON_TEXT_SCREEN, id);

  screen->text = text;
  screen->default_font = default_font;
  screen->mode = MODE_RAINBOW_ICON_TEXT_SCREEN;
  screen->icon_name = id;
  screen->icon = icon;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Rainbow icon text screen icon: %d iconname: %s text: %s lifetime: %d screen_time: %d", icon,
           iconname.c_str(), text.c_str(), (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::icon_prognosis_screen(std::string iconname, std::string text, std::string prognosis, int32_t lifetime,
                                       int32_t screen_time, bool default_font) {
  this->icon_prognosis_screen_rgb(iconname, text, prognosis, lifetime, screen_time, default_font, C_BLACK, C_BLACK,
                                  C_BLACK);
}

void PixelClock::icon_prognosis_screen_rgb(std::string iconname, std::string text, std::string prognosis,
                                           int32_t lifetime, int32_t screen_time, bool default_font, int32_t r,
                                           int32_t g, int32_t b) {
  std::string ic = get_icon_name(iconname);
  std::string id = get_screen_id(iconname);

  uint8_t icon = this->find_icon_checked_(ic);
  JsonDocument doc;
  if (deserializeJson(doc, prognosis) || !doc.is<JsonArray>()) {
    return;
  }
  JsonArray array = doc.as<JsonArray>();
  if (array.size() > 72) {
    return;
  }

  PixelClock_Queue *screen = this->find_mode_icon_queue_element(MODE_PROGNOSIS_SCREEN, id);

  screen->text = text;
  screen->text_color = Color(r, g, b);
  screen->default_font = default_font;
  screen->mode = MODE_PROGNOSIS_SCREEN;
  screen->icon_name = id;
  screen->icon = icon;
  screen->progress = 0;
  screen->calc_scroll_time(text, screen_time);
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }

  if (screen->sbitmap == NULL) {
    screen->sbitmap = new Color[24]();
  }

  // extract the 24 color values
  uint8_t red = 0;
  uint8_t gre = 0;
  uint8_t blu = 0;

  uint16_t i = 0;
  for (JsonVariant v : array) {
    if (i % 3 == 0) {
      red = v.as<int>();
    }
    if (i % 3 == 1) {
      gre = v.as<int>();
    }
    if (i % 3 == 2) {
      blu = v.as<int>();

      screen->sbitmap[static_cast<uint8_t>(i / 3)] = Color(red, gre, blu);
    }

    i++;
  }

  if (r + g + b == C_BLACK) {
    screen->text_color = screen->sbitmap[0];
  }

  for (auto *t : on_add_screen_triggers_) {
    t->process(screen->icon_name, (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Icon prognosis screen prognosis: %s", prognosis.c_str());
  ESP_LOGD(TAG, "Icon prognosis screen icon: %d iconname: %s text: %s prognosis: %d lifetime: %d screen_time: %d", icon,
           iconname.c_str(), text.c_str(), static_cast<uint8_t>(i / 3), (int) lifetime, (int) screen_time);
  screen->status();
}

void PixelClock::prognosis_shift(std::string iconname, int32_t shift_time, int32_t r, int32_t g, int32_t b) {
  std::string id = get_screen_id(iconname);
  bool found = false;

  for (uint8_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == MODE_PROGNOSIS_SCREEN) {
      bool match = false;
      if (this->string_has_ending(id, "*")) {
        std::string prefix = id.substr(0, id.length() - 1);
        match = (this->queue[i]->icon_name.rfind(prefix, 0) == 0);
      } else {
        match = (this->queue[i]->icon_name == id);
      }

      if (match) {
        found = true;
        PixelClock_Queue *screen = this->queue[i];
        screen->progressbar_back_color =
            (r + g + b == C_BLACK) ? esphome::display::COLOR_OFF : Color((uint8_t) r, (uint8_t) g, (uint8_t) b);

        if (shift_time > 0) {
          uint8_t steps = static_cast<uint8_t>(
              std::clamp<int32_t>((shift_time + PIXEL_CLOCK_PROGNOSIS_STEP / 2) / PIXEL_CLOCK_PROGNOSIS_STEP, 1, 255));
          screen->progress = static_cast<int8_t>(steps);
          // Align endtime with quantized steps so the initial pixel holds for its full interval
          screen->endtime = this->get_tick() + static_cast<float>(steps) * PIXEL_CLOCK_PROGNOSIS_STEP * 60000.0f;
        } else {
          screen->progress = 0;
        }

        ESP_LOGD(TAG, "Prognosis shift: iconname: %s shift_time: %d steps: %d back_color: r:%d g:%d b:%d",
                 iconname.c_str(), (int) shift_time, static_cast<uint8_t>(screen->progress), (int) r, (int) g, (int) b);
        screen->status();
      }
    }
  }

  if (!found) {
    ESP_LOGW(TAG, "Prognosis shift: screen %s not found", iconname.c_str());
  }
}

PixelClock_Queue *PixelClock::find_icon_queue_element(uint8_t icon) {
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (((this->queue[i]->mode == MODE_ICON_SCREEN) || (this->queue[i]->mode == MODE_RAINBOW_ICON) ||
         (this->queue[i]->mode == MODE_ICON_PROGRESS)) &&
        (this->queue[i]->icon == icon)) {
      ESP_LOGD(TAG, "Icon screen: found by icon");
      return this->queue[i];
    }
  }
  return this->find_free_queue_element();
}

PixelClock_Queue *PixelClock::find_free_queue_element() {
  float ts = this->get_tick();
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->endtime < ts) {
      ESP_LOGD(TAG, "Free screen: found by endtime %d", i);
      this->queue[i]->reset();
      return this->queue[i];
    }
  }
  this->queue[0]->reset();
  return this->queue[0];
}

PixelClock_Queue *PixelClock::find_mode_queue_element(uint8_t mode) {
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == mode) {
      ESP_LOGD(TAG, "Find screen: found by mode %d", i);
      return this->queue[i];
    }
  }
  return this->find_free_queue_element();
}

PixelClock_Queue *PixelClock::find_mode_icon_queue_element(uint8_t mode, const std::string &name) {
  for (size_t i = 0; i < MAXQUEUE; i++) {
    if (this->queue[i]->mode == mode && this->queue[i]->icon_name == name) {
      ESP_LOGD(TAG, "Find screen: found by mode %d icon %s", i, name.c_str());
      return this->queue[i];
    }
  }
  return this->find_free_queue_element();
}

void PixelClock::set_show_seconds(bool b) {
  this->show_seconds = b;
  ESP_LOGI(TAG, "Show seconds: %s", ONOFF(b));
}

void PixelClock::set_show_day_of_week(bool b) {
  this->show_day_of_week = b;
  ESP_LOGI(TAG, "Show day of week: %s", ONOFF(b));
}

void PixelClock::set_brightness(int32_t value) {
  if (value >= 0 && value < 256) {
    this->target_brightness_ = value;
    float br = (float) value / (float) 255;
    ESP_LOGI(TAG, "Set brightness %d => %.2f %%", (int) value, 100 * br);
  }
}

#ifdef PIXEL_CLOCK_ADV_BITMAP
void PixelClock::set_brightness_silent(int32_t value) {
  if (value >= 0 && value < 256) {
    this->target_brightness_ = value;
  }
}
#endif

uint8_t PixelClock::get_brightness() { return this->brightness_; }

void PixelClock::set_clock_time(uint16_t t) { this->clock_time = t; }

void PixelClock::set_display(addressable_light::AddressableLightDisplay *disp) {
  this->display = disp;
  this->show_display = true;
  this->night_mode = false;
  this->weekday_accent = false;
  ESP_LOGD(TAG, "Set display");
}

#ifdef USE_GRAPH
void PixelClock::set_graph(graph::Graph *graph) {
  this->graph = graph;
  ESP_LOGD(TAG, "Set graph");
}

void PixelClock::graph_screen(int32_t lifetime, int32_t screen_time) {
  ESP_LOGD(TAG, "Graph screen: lifetime: %d screen_time: %d", (int) lifetime, (int) screen_time);

  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_GRAPH_SCREEN);

  screen->mode = MODE_GRAPH_SCREEN;
  screen->icon = MAXICONS;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif

  this->graph->set_height(8);
  this->graph->set_width(32);

  for (auto *t : on_add_screen_triggers_) {
    t->process("graph", (uint8_t) screen->mode);
  }
  screen->status();
}

void PixelClock::icon_graph_screen(std::string iconname, int32_t lifetime, int32_t screen_time) {
  uint8_t icon = this->find_icon(iconname.c_str());

  if (icon == MAXICONS) {
    ESP_LOGW(TAG, "Graph screen with icon: icon %d not found => default: 0", icon);
    for (auto *t : on_icon_error_triggers_) {
      t->process(iconname);
    }
    graph_screen(lifetime, screen_time);
    return;
  }

  PixelClock_Queue *screen = this->find_mode_queue_element(MODE_GRAPH_SCREEN);

  screen->mode = MODE_GRAPH_SCREEN;
  screen->icon = icon;
  screen->icon_name = iconname;
  screen->screen_time_ = screen_time * 1000.0;
  if (lifetime < 0) {
    screen->endtime = INFINITY;
  } else {
    screen->endtime = this->get_tick() + (lifetime > 0 ? lifetime * 60000.0 : screen->screen_time_);
  }
#ifdef PIXEL_CLOCK_USE_VERTICAL_SCROLL
  screen->pixels_ = 0;
  screen->scroll_reset = 32;
#endif

  this->graph->set_height(8);
  this->graph->set_width(24);

  for (auto *t : on_add_screen_triggers_) {
    t->process("graph", (uint8_t) screen->mode);
  }
  ESP_LOGD(TAG, "Graph screen with icon: icon: %d iconname: %s lifetime: %d screen_time:%d ", icon, iconname.c_str(),
           (int) lifetime, (int) screen_time);
  screen->status();
}

#endif

void PixelClock::set_clock(time::RealTimeClock *clock) {
  this->clock = clock;
  ESP_LOGD(TAG, "Set clock");
}

void PixelClock::draw_day_of_week(int32_t ypos, bool small) {
  if (!this->show_day_of_week)
    return;

  // Normalize day of week index to [0..6] based on configured week start
  uint8_t dow = this->clock->now().day_of_week - 1;  // SUN = 0
  if constexpr (PIXEL_CLOCK_WEEK_START) {
    dow = (dow + 6) % 7;  // MON = 0 .. SUN = 6
  }

  bool compact_weekdays = this->weekday_accent && this->brightness_ < 50;
  int32_t y = ypos + 7;
  uint8_t start_x = small ? ((this->icon_to_9 == 3) ? 11 : 10) : 2;
  uint8_t offset = small ? 1 : 2;  // Horizontal span from x1 to x2
  uint8_t step = small ? 3 : 4;    // Pitch between day indicators

  for (uint8_t i = 0; i <= 6; i++) {
    int32_t x1 = start_x + i * step;
    int32_t x2 = x1 + offset;

    if (i == dow) {
      this->display->line(x1, y, x2, y, this->today_color);
    } else if (compact_weekdays) {
      int32_t dot_x = small ? (i < dow ? x2 : x1) : (x1 + 1);
      this->display->draw_pixel_at(dot_x, y, this->weekday_color);
    } else {
      this->display->line(x1, y, x2, y, this->weekday_color);
    }
  }
}

#ifdef PIXEL_CLOCK_ADV_CLOCK
void PixelClock::set_clock_infotext_color(int32_t lr, int32_t lg, int32_t lb, int32_t rr, int32_t rg, int32_t rb,
                                          bool df, int32_t y_offset) {
  this->info_clock_lcolor = Color((uint8_t) lr, (uint8_t) lg, (uint8_t) lb);
  this->info_clock_rcolor = Color((uint8_t) rr, (uint8_t) rg, (uint8_t) rb);
  this->info_clock_font = df;
  this->info_clock_y_offset = y_offset;
  ESP_LOGD(TAG, "Info clock text color left: r: %d g: %d b: %d right: r: %d g: %d b: %d y_offset %d", (int) lr,
           (int) lg, (int) lb, (int) rr, (int) rg, (int) rb, (int) y_offset);
}

void PixelClock::set_date_infotext_color(int32_t lr, int32_t lg, int32_t lb, int32_t rr, int32_t rg, int32_t rb,
                                         bool df, int32_t y_offset) {
  this->info_date_lcolor = Color((uint8_t) lr, (uint8_t) lg, (uint8_t) lb);
  this->info_date_rcolor = Color((uint8_t) rr, (uint8_t) rg, (uint8_t) rb);
  this->info_date_font = df;
  this->info_date_y_offset = y_offset;
  ESP_LOGD(TAG, "Info date text color left: r: %d g: %d b: %d right: r: %d g: %d b: %d y_offset %d", (int) lr, (int) lg,
           (int) lb, (int) rr, (int) rg, (int) rb, (int) y_offset);
}

void PixelClock::set_adv_clock_color(int32_t hr, int32_t hg, int32_t hb, int32_t mr, int32_t mg, int32_t mb, int32_t sr,
                                     int32_t sg, int32_t sb) {
  this->hour_color = Color((uint8_t) hr, (uint8_t) hg, (uint8_t) hb);
  this->minutes_color = Color((uint8_t) mr, (uint8_t) mg, (uint8_t) mb);
  this->spacer_color = Color((uint8_t) sr, (uint8_t) sg, (uint8_t) sb);
  ESP_LOGD(TAG, "Advanced clock color hour: r: %d g: %d b: %d minutes: r: %d g: %d b: %d spacer: r: %d g: %d b: %d",
           (int) hr, (int) hg, (int) hb, (int) mr, (int) mg, (int) mb, (int) sr, (int) sg, (int) sb);
}

static std::vector<std::string> tokenize_strftime_format(const std::string &format) {
  std::vector<std::string> parts;
  std::string sep;
  for (size_t i = 0; i < format.length();) {
    if (format[i] == '%' && i + 1 < format.length() && !std::isdigit(static_cast<unsigned char>(format[i + 1]))) {
      if (!sep.empty()) {
        parts.push_back(sep);
        sep.clear();
      }
      parts.push_back(format.substr(i, 2));
      i += 2;
    } else {
      sep += format[i++];
    }
  }
  if (!sep.empty()) {
    parts.push_back(sep);
  }
  return parts;
}

bool PixelClock::draw_clock(const std::string &format, esphome::display::BaseFont *font, Color color, int32_t xpos,
                            int32_t ypos) {
  auto tokens = tokenize_strftime_format(format);
  if (tokens.size() < 3 || tokens.size() > 5 || (tokens[0] != "%H" && tokens[0] != "%I") || tokens[2] != "%M" ||
      tokens[1].length() != 1) {
    return false;
  }
  if (tokens.size() >= 4 && tokens[3].length() != 1) {
    return false;
  }
  if (tokens.size() == 5 && tokens[4] != "%S" && tokens[4] != "%p") {
    return false;
  }

#ifdef PIXEL_CLOCK_FLIP_FLOP
  static uint8_t hours;
  static uint8_t minutes;
  static uint8_t seconds;
  static uint8_t ystep = 0;

  uint8_t h = this->clock->now().hour;
  uint8_t m = this->clock->now().minute;
  uint8_t s = this->clock->now().second;
#endif

  std::vector<std::string> parts;
  std::vector<uint8_t> len;
  std::string sep = "";

  uint8_t full_length = 0;

  for (const auto &output_token : tokens) {
    std::string output = output_token;

    if (output.length() > 0) {
      if (output.find('%') != std::string::npos) {
        if (this->replace_time_date_active && output == "%p")  // check for replace active
        {
          output = this->clock->now().strftime(output);
          output = this->replace_time_date(output);

#ifdef PIXEL_CLOCK_FLIP_FLOP
          seconds = s;  // Disable Flip Flop for Seconds if AM/PM
#endif
        } else {
#ifdef PIXEL_CLOCK_FLIP_FLOP
          if (output == "%I" && h > 12)  // check for 12-hour clock
          {
            h = h - 12;  // Switch to 12-hour clock
          }
#endif
          output = this->clock->now().strftime(output);
        }
      } else if (sep == "") {
        sep = output;
      }

      parts.push_back(output);
      len.push_back(output.length() > 0 ? this->GetTextWidth(font, "%s", output.c_str()) : 0);
      full_length += len.back();
    }
  }

  int32_t x = xpos - full_length / 2;
  for (int32_t i = 0; i < parts.size(); i++) {
    if (parts.at(i).length() > 0) {
      if (!(this->show_seconds && parts.at(i) == sep && (this->clock->now().second % 2 == 1))) {
        Color c_ = i == 0               ? this->hour_color
                   : i == 2             ? this->minutes_color
                   : parts.at(i) == sep ? this->spacer_color
                                        : color;
        if (c_.r + c_.g + c_.b == C_BLACK) {
          c_ = color;
        }

#ifdef PIXEL_CLOCK_FLIP_FLOP
        bool step = false;
        uint8_t y = ystep / PIXEL_CLOCK_FLIP_FLOP_SPEED;

        if (i == 0)  // Hours
        {
          if (h != hours) {
            step = true;
            if (h / 10 != hours / 10) {
              this->display->printf(x, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (h / 10));
              this->display->printf(x, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (hours / 10));
            } else {
              this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (h / 10));
            }
            uint8_t xstep = this->GetTextWidth(font, "%c", parts.at(i).c_str()[1]);
            if (h % 10 != hours % 10) {
              this->display->printf(x + xstep, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (h % 10));
              this->display->printf(x + xstep, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (hours % 10));
            } else {
              this->display->printf(x + xstep, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (h % 10));
            }
          } else {
            this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());
          }
        } else if (i == 2)  // Minutes
        {
          if (m != minutes) {
            step = true;
            if (m / 10 != minutes / 10) {
              this->display->printf(x, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (m / 10));
              this->display->printf(x, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (minutes / 10));
            } else {
              this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (m / 10));
            }
            uint8_t xstep = this->GetTextWidth(font, "%c", parts.at(i).c_str()[1]);
            if (m % 10 != minutes % 10) {
              this->display->printf(x + xstep, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (m % 10));
              this->display->printf(x + xstep, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (minutes % 10));
            } else {
              this->display->printf(x + xstep, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (m % 10));
            }
          } else {
            this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());
          }
        } else if (i == 4)  // Seconds
        {
          if (s != seconds) {
            step = true;
            if (s / 10 != seconds / 10) {
              this->display->printf(x, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (s / 10));
              this->display->printf(x, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (seconds / 10));
            } else {
              this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (s / 10));
            }
            uint8_t xstep = this->GetTextWidth(font, "%c", parts.at(i).c_str()[1]);
            if (s % 10 != seconds % 10) {
              this->display->printf(x + xstep, ypos + y - 8, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (s % 10));
              this->display->printf(x + xstep, ypos + y, font, c_, display::TextAlign::BASELINE_LEFT, "%d",
                                    (int) (seconds % 10));
            } else {
              this->display->printf(x + xstep, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%d", (int) (s % 10));
            }
          } else {
            this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());
          }
        } else {
          this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());
        }

        if (step) {
          ystep++;
          if (ystep == 8 * PIXEL_CLOCK_FLIP_FLOP_SPEED) {
            hours = h;
            minutes = m;
            seconds = s;
            ystep = 0;
          }
        }
#else
        this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());
#endif
      }
      x += len.at(i);
    }
  }

  return true;
}

bool PixelClock::draw_date(const std::string &format, esphome::display::BaseFont *font, Color color, int32_t xpos,
                           int32_t ypos) {
  auto tokens = tokenize_strftime_format(format);
  if (tokens.size() < 3 || tokens.size() > 6 || tokens[0].rfind('%', 0) != 0 || tokens[2].rfind('%', 0) != 0) {
    return false;
  }
  if (tokens.size() >= 5 && tokens[4].rfind('%', 0) != 0) {
    return false;
  }

  std::vector<std::string> parts;
  std::vector<uint8_t> len;
  std::string sep = "";

  uint8_t full_length = 0;

  for (const auto &output_token : tokens) {
    std::string output = output_token;

    if (output.length() > 0) {
      if (output.find('%') != std::string::npos) {
        if (this->replace_time_date_active &&
            (output == "%a" || output == "%A" || output == "%b" || output == "%B"))  // check for replace active
        {
          output = this->clock->now().strftime(output);
          output = this->replace_time_date(output);
        } else {
          output = this->clock->now().strftime(output);
        }
      } else if (sep == "") {
        sep = output;
      }

      parts.push_back(output);
      len.push_back(output.length() > 0 ? this->GetTextWidth(font, "%s", output.c_str()) : 0);
      full_length += len.back();
    }
  }

  uint8_t x = xpos - full_length / 2;
  for (int32_t i = 0; i < parts.size(); i++) {
    if (parts.at(i).length() > 0) {
      Color c_ = parts.at(i) == sep ? this->spacer_color : color;
      if (c_.r + c_.g + c_.b == C_BLACK) {
        c_ = color;
      }
      this->display->printf(x, ypos, font, c_, display::TextAlign::BASELINE_LEFT, "%s", parts.at(i).c_str());

      x += len.at(i);
    }
  }

  return true;
}
#endif

void PixelClock::draw_text(const std::string &text, esphome::display::BaseFont *font, Color color, int32_t xpos,
                           int32_t ypos) {
#ifdef PIXEL_CLOCK_MULTICOLOR_TEXT
  std::size_t pos = text.find('#');
  if (pos == std::string::npos) {
    this->display->print(xpos, ypos, font, color, esphome::display::TextAlign::BASELINE_LEFT, text.c_str());
    return;
  }

  if (this->text_for_draw.empty()) {
    Color c = color;
    Color next_color;
    std::string segment;

    for (size_t i = 0; i < text.length();) {
      if (try_parse_hex_color(text, i, color, next_color)) {
        if (!segment.empty()) {
          this->text_for_draw.push_back({c, segment, this->GetTextWidth(font, "%s", segment.c_str())});
          segment.clear();
        }
        c = next_color;
        i += 7;
      } else {
        segment += text[i++];
      }
    }

    if (!segment.empty()) {
      this->text_for_draw.push_back({c, segment, this->GetTextWidth(font, "%s", segment.c_str())});
    }
  }

  int32_t x = xpos;
  for (const auto &i : this->text_for_draw) {
    this->display->print(x, ypos, font, std::get<0>(i), esphome::display::TextAlign::BASELINE_LEFT,
                         std::get<1>(i).c_str());
    x += std::get<2>(i);
  }
#else
  this->display->print(xpos, ypos, font, color, esphome::display::TextAlign::BASELINE_LEFT, text.c_str());
#endif
}

#ifdef PIXEL_CLOCK_RAINBOW_SHIMMER
void PixelClock::draw_rainbow_text(const std::string &text, esphome::display::BaseFont *font, int32_t xpos,
                                   int32_t ypos) {
  uint16_t str_len = GetTextCharCount(text);
  uint16_t x = 0;
  size_t byte_pos = 0;
  char ch_buf[5];

  for (uint16_t i = 0; i < str_len && byte_pos < text.length(); i++) {
    uint8_t hue = this->hue_ + (str_len > 1 ? remap((int) i, 0, (int) str_len - 1, 0, 255) : 0);
    Color color = esphome::light::ESPHSVColor(hue, 255, 240).to_rgb();

    size_t len = utf8_char_len(static_cast<unsigned char>(text[byte_pos]));
    if (byte_pos + len > text.length()) {
      len = text.length() - byte_pos;
    }
    memcpy(ch_buf, text.data() + byte_pos, len);
    ch_buf[len] = '\0';
    byte_pos += len;

    this->display->print(x + xpos, ypos, font, color, display::TextAlign::BASELINE_LEFT, ch_buf);
    x += this->GetTextBounds(font, ch_buf);
  }
}
#endif

void PixelClock::set_weekday_char_count(uint8_t i) { this->weekday_char_count = i; }

std::string PixelClock::GetWeekdayChar(int32_t position) { return GetTextChar(PIXEL_CLOCK_WEEKDAYTEXT, position); }

std::string PixelClock::GetTextChar(const std::string &text, int32_t position) {
  if (position < 0) {
    return "";
  }
  int32_t pos = 0;
  for (size_t i = 0; i < text.length();) {
    size_t len = utf8_char_len(static_cast<unsigned char>(text[i]));
    if (i + len > text.length()) {
      len = text.length() - i;
    }
    if (pos == position) {
      return text.substr(i, len);
    }
    i += len;
    pos++;
  }
  return "";
}

#ifdef PIXEL_CLOCK_RAINBOW_SHIMMER
int32_t PixelClock::GetTextCharCount(const std::string &text) {
  int32_t count = 0;
  for (size_t i = 0; i < text.length();) {
    size_t len = utf8_char_len(static_cast<unsigned char>(text[i]));
    i += (i + len <= text.length()) ? len : (text.length() - i);
    count++;
  }
  return count;
}
#endif

int32_t PixelClock::GetTextBounds(esphome::display::BaseFont *font, const char *buffer) {
  int x = 0;       // A pointer to store the returned x coordinate of the upper left corner in.
  int y = 0;       // A pointer to store the returned y coordinate of the upper left corner in.
  int width = 0;   // A pointer to store the returned text width in.
  int height = 0;  // A pointer to store the returned text height in.
  this->display->get_text_bounds(0, 0, buffer, font, esphome::display::TextAlign::TOP_LEFT, &x, &y, &width, &height);
  return width;
}

int32_t PixelClock::GetTextWidth(esphome::display::BaseFont *font, const char *formatting, const char raw_char) {
  char temp_buffer[80];
  snprintf(temp_buffer, sizeof(temp_buffer), formatting, raw_char);
  return GetTextBounds(font, temp_buffer);
}

int32_t PixelClock::GetTextWidth(esphome::display::BaseFont *font, const char *formatting, const char *raw_text) {
  if (strcmp(formatting, "%s") == 0) {
    return GetTextBounds(font, raw_text);
  }
  char temp_buffer[80];
  snprintf(temp_buffer, sizeof(temp_buffer), formatting, raw_text);
  return GetTextBounds(font, temp_buffer);
}

int32_t PixelClock::GetTextWidth(esphome::display::BaseFont *font, const char *formatting, const int32_t raw_int) {
  char temp_buffer[80];
  snprintf(temp_buffer, sizeof(temp_buffer), formatting, raw_int);
  return GetTextBounds(font, temp_buffer);
}

int32_t PixelClock::GetTextWidth(esphome::display::BaseFont *font, const char *formatting, const float raw_float) {
  char temp_buffer[80];
  snprintf(temp_buffer, sizeof(temp_buffer), formatting, raw_float);
  return GetTextBounds(font, temp_buffer);
}

int32_t PixelClock::GetTextWidth(esphome::display::BaseFont *font, const char *formatting, esphome::ESPTime time) {
  auto c_tm = time.to_c_tm();
  char temp_buffer[80];
  strftime(temp_buffer, sizeof(temp_buffer), formatting, &c_tm);
  return GetTextBounds(font, temp_buffer);
}

uint32_t PixelClock::IntToBits(uint32_t data, uint32_t newBitValues, unsigned nbits, unsigned startbit) {
  uint32_t mask = (1UL << nbits) - 1;
  uint32_t smask = ~(mask << startbit);
  data = (data & smask) | ((newBitValues & mask) << startbit);
  return data;
}

uint32_t PixelClock::BitsToInt(uint32_t source, unsigned from, unsigned to) {
  unsigned mask = ((1UL << (to - from + 1)) - 1) << from;
  return (source & mask) >> from;
}

void PixelClock::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Pixel Clock: %s\n"
                "  Icons: %d of %d\n"
                "  Clock interval: %d s\n"
                "  Date format: %s\n"
                "  Time format: %s\n"
                "  Interval (ms) scroll: %d",
                PIXEL_CLOCK_VERSION, this->icon_count, MAXICONS, PIXEL_CLOCK_CLOCK_INTERVAL, PIXEL_CLOCK_DATE_FORMAT,
                PIXEL_CLOCK_TIME_FORMAT, PIXEL_CLOCK_SCROLL_INTERVAL);
  if (this->show_day_of_week) {
    ESP_LOGCONFIG(TAG, "  Show day of week");
  }
#ifdef PIXEL_CLOCK_USE_RTL
  ESP_LOGCONFIG(TAG, "  RTL Activated");
#endif
#ifdef PIXEL_CLOCK_BLEND_STEPS
  ESP_LOGCONFIG(TAG, "  Fade In Activated: %d steps", PIXEL_CLOCK_BLEND_STEPS);
#endif
  ESP_LOGCONFIG(TAG,
                "  Weekstart: %s\n"
                "  Weekdays: %s (Count: %d)\n"
                "  Display: %s\n"
                "  Night mode: %s\n"
                "  Weekday accent: %s\n"
                "  Replace Time and Date: %s",
                PIXEL_CLOCK_WEEK_START ? LOG_STR_LITERAL("Monday") : LOG_STR_LITERAL("Sunday"), PIXEL_CLOCK_WEEKDAYTEXT,
                this->weekday_char_count, ONOFF(this->show_display), ONOFF(this->night_mode),
                ONOFF(this->weekday_accent), ONOFF(this->replace_time_date_active));
  if (this->replace_time_date_active) {
    ESP_LOGCONFIG(TAG,
                  "  Replace from: %s\n"
                  "  Replace to  : %s",
                  PIXEL_CLOCK_REPLACE_TIME_DATE_FROM, PIXEL_CLOCK_REPLACE_TIME_DATE_TO);
  }
}

void PixelClock::add_icon(PixelClock_Icon *icon) {
  this->icons[this->icon_count] = icon;
  ESP_LOGD(TAG, "Add icon No.: %d name: %s frame_duration: %d ms", this->icon_count, icon->name.c_str(),
           icon->frame_duration);
  this->icon_count++;
}

void PixelClock::draw_alarm() {
  uint8_t size = this->BitsToInt(this->display_indicator, 0, 2);
  if (size > 2) {
    this->display->line(31, 2, 29, 0, this->alarm_color);
  }
  if (size > 1) {
    this->display->draw_pixel_at(30, 0, this->alarm_color);
    this->display->draw_pixel_at(31, 1, this->alarm_color);
  }
  if (size > 0) {
    this->display->draw_pixel_at(31, 0, this->alarm_color);
  }
}

#ifdef PIXEL_CLOCK_RCINDICATOR
void PixelClock::draw_rcindicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 3, 6);
  if (size > 0) {
    this->display->line(31, 4 - size / 2, 31, 3 + size / 2, this->rcindicator_color);
  }
}
#endif

#ifdef PIXEL_CLOCK_RBINDICATOR
void PixelClock::draw_rindicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 7, 9);
  if (size > 2) {
    this->display->line(31, 5, 29, 7, this->rbindicator_color);
  }

  if (size > 1) {
    this->display->draw_pixel_at(30, 7, this->rbindicator_color);
    this->display->draw_pixel_at(31, 6, this->rbindicator_color);
  }

  if (size > 0) {
    this->display->draw_pixel_at(31, 7, this->rbindicator_color);
  }
}
#endif

#ifdef PIXEL_CLOCK_LTINDICATOR
void PixelClock::draw_ltindicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 10, 12);
  if (size > 2) {
    this->display->line(0, 2, 2, 0, this->ltindicator_color);
  }

  if (size > 1) {
    this->display->draw_pixel_at(1, 0, this->ltindicator_color);
    this->display->draw_pixel_at(0, 1, this->ltindicator_color);
  }

  if (size > 0) {
    this->display->draw_pixel_at(0, 0, this->ltindicator_color);
  }
}
#endif

#ifdef PIXEL_CLOCK_LCINDICATOR
void PixelClock::draw_lcindicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 14, 16);
  if (size > 0) {
    this->display->line(0, 4 - size / 2, 0, 3 + size / 2, this->lcindicator_color);
  }
}
#endif

#ifdef PIXEL_CLOCK_LBINDICATOR
void PixelClock::draw_lindicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 17, 19);
  if (size > 2) {
    this->display->line(0, 5, 2, 7, this->lbindicator_color);
  }

  if (size > 1) {
    this->display->draw_pixel_at(1, 7, this->lbindicator_color);
    this->display->draw_pixel_at(0, 6, this->lbindicator_color);
  }

  if (size > 0) {
    this->display->draw_pixel_at(0, 7, this->lbindicator_color);
  }
}
#endif

#ifdef PIXEL_CLOCK_ICINDICATOR
void PixelClock::draw_icon_indicator() {
  uint8_t size = this->BitsToInt(this->display_indicator, 20, 27);
  if (size > 0) {
    for (auto id : PIXEL_CLOCK_CONF_ICON_INDICATOR_SCREENS) {
      if (this->queue[this->screen_pointer]->mode == id) {
        if ((this->queue[this->screen_pointer]->mode == MODE_ICON_CLOCK && this->icon_to_9 == 1) ||
            (this->queue[this->screen_pointer]->mode == MODE_ICON_DATE && this->icon_to_9 == 2) ||
            (this->icon_to_9 == 3)) {
          if (this->icon_indicator_height == 1) {
            this->display->line(4 - size / 2, this->icon_indicator_y_pos, 4 + size / 2, this->icon_indicator_y_pos,
                                this->icon_indicator_color);
          } else {
            this->display->filled_rectangle(4 - size / 2, this->icon_indicator_y_pos, size, this->icon_indicator_height,
                                            this->icon_indicator_color);
          }
        } else {
          if (this->icon_indicator_height == 1) {
            this->display->line(4 - size / 2, this->icon_indicator_y_pos, 3 + size / 2, this->icon_indicator_y_pos,
                                this->icon_indicator_color);
          } else {
            this->display->filled_rectangle(4 - size / 2, this->icon_indicator_y_pos, size, this->icon_indicator_height,
                                            this->icon_indicator_color);
          }
        }
        break;
      }
    }
  }
}
#endif

void HOT PixelClock::draw() {
  if (!this->is_running || !this->show_display || this->screen_pointer == MAXQUEUE) {
    return;
  }

  this->queue[this->screen_pointer]->draw();

#ifdef PIXEL_CLOCK_GAUGE
  if (this->queue[this->screen_pointer]->mode != MODE_FULL_SCREEN &&
      this->queue[this->screen_pointer]->mode != MODE_BITMAP_SCREEN &&
      this->queue[this->screen_pointer]->mode != MODE_ICON_PROGRESS &&
      this->queue[this->screen_pointer]->mode != MODE_TEXT_PROGRESS) {
    this->draw_gauge();
  }
#endif

#ifndef PIXEL_CLOCK_ALWAYS_SHOW_RLINDICATORS
  if (this->queue[this->screen_pointer]->mode != MODE_CLOCK && this->queue[this->screen_pointer]->mode != MODE_DATE &&
      this->queue[this->screen_pointer]->mode != MODE_FULL_SCREEN &&
      this->queue[this->screen_pointer]->mode != MODE_BITMAP_SCREEN) {
#endif

#ifdef PIXEL_CLOCK_RCINDICATOR
    this->draw_rcindicator();
#endif

#ifdef PIXEL_CLOCK_RBINDICATOR
    this->draw_rindicator();
#endif

#ifndef PIXEL_CLOCK_ALWAYS_SHOW_RLINDICATORS
    if (this->queue[this->screen_pointer]->mode != MODE_ICON_SCREEN &&
        this->queue[this->screen_pointer]->mode != MODE_RAINBOW_ICON &&
        this->queue[this->screen_pointer]->mode != MODE_PROGNOSIS_SCREEN
#ifdef PIXEL_CLOCK_GAUGE
        && !this->display_gauge
#endif
    ) {
#endif
#ifdef PIXEL_CLOCK_LTINDICATOR
      this->draw_ltindicator();
#endif
#ifdef PIXEL_CLOCK_LCINDICATOR
      this->draw_lcindicator();
#endif
#ifdef PIXEL_CLOCK_LBINDICATOR
      this->draw_lindicator();
#endif

#ifndef PIXEL_CLOCK_ALWAYS_SHOW_RLINDICATORS
    }
  }
#endif

  this->draw_alarm();

#ifdef PIXEL_CLOCK_ICINDICATOR
  this->draw_icon_indicator();
#endif
}

void PixelClockStartRunningTrigger::process() { this->trigger(); }
void PixelClockEmptyQueueTrigger::process() { this->trigger(); }
void PixelClockNextScreenTrigger::process(const std::string &iconname, const std::string &text) {
  this->trigger(iconname, text);
}
void PixelClockAddScreenTrigger::process(const std::string &iconname, uint8_t mode) { this->trigger(iconname, mode); }
void PixelClockIconErrorTrigger::process(const std::string &iconname) { this->trigger(iconname); }
void PixelClockExpiredScreenTrigger::process(const std::string &iconname, const std::string &text) {
  this->trigger(iconname, text);
}
void PixelClockNextClockTrigger::process() { this->trigger(); }
void PixelClockShowDisplayTrigger::process(bool state) { this->trigger(state); }
void PixelClockNightModeTrigger::process(bool state) { this->trigger(state); }
#ifdef PIXEL_CLOCK_USE_TIMER
void PixelClockTimerFinishedTrigger::process(const std::string &iconname) { this->trigger(iconname); }
#endif

}  // namespace esphome::pixel_clock
