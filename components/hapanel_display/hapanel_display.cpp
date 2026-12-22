#include "hapanel_display.h"

#include <cstdio>

#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"

namespace esphome {
namespace hapanel {

static const char *const TAG = "hapanel";
static HaPanelDisplay *g_self = nullptr;  // LVGL callbacks are plain functions; there is one display component.

// Colours (dark look, like HA Panel's default dark theme).
static const uint32_t COL_BG = 0x111318;
static const uint32_t COL_TILE = 0x1f2229;
static const uint32_t COL_TEXT = 0xe8eaed;
static const uint32_t COL_MUTED = 0x9aa0a6;
static const uint32_t COL_ON = 0xf2b94b;      // a light or switch that is on
static const uint32_t COL_ON_TEXT = 0x1b1300;


static TileKind kind_of(const std::string &k) {
  if (k == "light") return TileKind::LIGHT;
  if (k == "sensor") return TileKind::SENSOR;
  if (k == "scene") return TileKind::SCENE;
  if (k == "heading") return TileKind::HEADING;
  return TileKind::SWITCH;
}

static void tile_clicked(lv_event_t *e) {
  auto *tile = static_cast<Tile *>(lv_event_get_user_data(e));
  if (g_self == nullptr || tile == nullptr) return;
  switch (tile->kind) {
    case TileKind::SWITCH:
    case TileKind::LIGHT:
      g_self->fire(tile->entity, "toggle", 0);
      break;
    case TileKind::SCENE:
      g_self->fire(tile->entity, "activate", 0);
      break;
    default:
      break;
  }
}

static void slider_released(lv_event_t *e) {
  auto *tile = static_cast<Tile *>(lv_event_get_user_data(e));
  if (g_self == nullptr || tile == nullptr || tile->slider == nullptr) return;
  g_self->fire(tile->entity, "brightness", (float) lv_slider_get_value(tile->slider));
}

void HaPanelDisplay::setup() {
  g_self = this;
  lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(COL_BG), 0);
  this->show_message_("HA Panel\nwartet auf Layout");
}

void HaPanelDisplay::fire(const std::string &entity, const std::string &action, float value) {
  ESP_LOGD(TAG, "action %s %s %.0f", entity.c_str(), action.c_str(), value);
  for (auto &cb : this->callbacks_) cb(entity, action, value);
}

void HaPanelDisplay::show_message_(const char *text) {
  lv_obj_t *scr = lv_screen_active();
  lv_obj_clean(scr);
  lv_obj_t *label = lv_label_create(scr);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_color(label, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(label);
}

void HaPanelDisplay::layout_chunk(const std::string &chunk, int index, int total) {
  if (index == 0) {
    this->pending_.clear();
    this->expected_ = total;
    this->received_ = 0;
  }
  if (index != this->received_ || total != this->expected_) {
    ESP_LOGW(TAG, "layout piece %d/%d out of order, waiting for a new layout", index, total);
    this->pending_.clear();
    this->expected_ = this->received_ = 0;
    return;
  }
  this->pending_ += chunk;
  this->received_++;
  if (this->received_ == this->expected_) {
    std::string json;
    json.swap(this->pending_);
    this->expected_ = this->received_ = 0;
    this->build_(json);
  }
}

void HaPanelDisplay::build_(const std::string &json) {
  JsonDocument doc = json::parse_json(json);
  JsonObject root = doc.as<JsonObject>();
  if (root.isNull() || !root["pages"].is<JsonArray>()) {
    ESP_LOGW(TAG, "layout is not valid JSON (%u bytes)", (unsigned) json.size());
    return;
  }
  int cols = root["cols"] | 3;
  int rows = root["rows"] | 3;
  if (cols < 1 || cols > 8 || rows < 1 || rows > 8) {
    ESP_LOGW(TAG, "layout grid %dx%d refused", cols, rows);
    return;
  }

  lv_obj_t *scr = lv_screen_active();
  lv_obj_clean(scr);
  for (auto *t : this->tiles_) delete t;
  this->tiles_.clear();
  this->by_entity_.clear();
  this->grids_.clear();

  lv_obj_t *view = lv_tileview_create(scr);
  lv_obj_set_size(view, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(view, lv_color_hex(COL_BG), 0);
  lv_obj_set_scrollbar_mode(view, LV_SCROLLBAR_MODE_OFF);

  std::vector<int32_t> col_dsc, row_dsc;
  for (int i = 0; i < cols; i++) col_dsc.push_back(LV_GRID_FR(1));
  col_dsc.push_back(LV_GRID_TEMPLATE_LAST);
  for (int i = 0; i < rows; i++) row_dsc.push_back(LV_GRID_FR(1));
  row_dsc.push_back(LV_GRID_TEMPLATE_LAST);
  this->grids_.push_back(col_dsc);
  this->grids_.push_back(row_dsc);
  const int32_t *cd = this->grids_.at(0).data();
  const int32_t *rd = this->grids_.at(1).data();

  int page_no = 0;
  JsonArray pages = root["pages"];
  int page_count = pages.size();
  for (JsonObject page : pages) {
    lv_obj_t *pg = lv_tileview_add_tile(view, page_no, 0, (lv_dir_t) (LV_DIR_LEFT | LV_DIR_RIGHT));
    lv_obj_set_style_pad_all(pg, 12, 0);
    lv_obj_set_flex_flow(pg, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(pg, 8, 0);

    lv_obj_t *head = lv_obj_create(pg);
    lv_obj_remove_style_all(head);
    lv_obj_set_size(head, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_t *title = lv_label_create(head);
    lv_label_set_text(title, page["title"] | "");
    lv_obj_set_style_text_color(title, lv_color_hex(COL_TEXT), 0);
    lv_obj_set_style_text_font(title, this->font_title_, 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 4, 0);
    if (page_count > 1) {
      char dots[16];
      snprintf(dots, sizeof(dots), "%d / %d", page_no + 1, page_count);
      lv_obj_t *pos = lv_label_create(head);
      lv_label_set_text(pos, dots);
      lv_obj_set_style_text_font(pos, this->font_text_, 0);
      lv_obj_set_style_text_color(pos, lv_color_hex(COL_MUTED), 0);
      lv_obj_align(pos, LV_ALIGN_RIGHT_MID, -4, 0);
    }

    lv_obj_t *grid = lv_obj_create(pg);
    lv_obj_remove_style_all(grid);
    lv_obj_set_width(grid, LV_PCT(100));
    lv_obj_set_flex_grow(grid, 1);
    lv_obj_set_grid_dsc_array(grid, cd, rd);
    lv_obj_set_style_pad_column(grid, 10, 0);
    lv_obj_set_style_pad_row(grid, 10, 0);

    for (JsonObject t : page["tiles"].as<JsonArray>()) {
      auto *tile = new Tile();
      tile->entity = t["e"] | "";
      tile->kind = kind_of(t["k"] | "switch");
      int c = t["c"] | 0, r = t["r"] | 0, w = t["w"] | 1, h = t["h"] | 1;
      if (c < 0 || r < 0 || w < 1 || h < 1 || c + w > cols || r + h > rows) {
        ESP_LOGW(TAG, "tile %s outside the grid, left out", tile->entity.c_str());
        delete tile;
        continue;
      }
      lv_obj_t *box = lv_obj_create(grid);
      tile->box = box;
      lv_obj_set_grid_cell(box, LV_GRID_ALIGN_STRETCH, c, w, LV_GRID_ALIGN_STRETCH, r, h);
      lv_obj_set_style_radius(box, 16, 0);
      lv_obj_set_style_border_width(box, 0, 0);
      lv_obj_set_style_pad_all(box, 12, 0);
      lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
      if (tile->kind == TileKind::HEADING) {
        lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
      } else {
        lv_obj_set_style_bg_color(box, lv_color_hex(COL_TILE), 0);
        lv_obj_add_event_cb(box, tile_clicked, LV_EVENT_CLICKED, tile);
      }

      tile->name = lv_label_create(box);
      lv_label_set_text(tile->name, t["n"] | tile->entity.c_str());
      lv_label_set_long_mode(tile->name, LV_LABEL_LONG_MODE_DOTS);
      lv_obj_set_style_text_font(tile->name, this->font_text_, 0);
      lv_obj_set_width(tile->name, LV_PCT(100));
      // one line only: DOTS needs a fixed height, otherwise the label wraps over the value
      lv_obj_set_height(tile->name, lv_font_get_line_height(this->font_text_));
      lv_obj_set_style_text_color(tile->name, lv_color_hex(tile->kind == TileKind::HEADING ? COL_MUTED : COL_TEXT), 0);
      lv_obj_align(tile->name, tile->kind == TileKind::HEADING ? LV_ALIGN_BOTTOM_LEFT : LV_ALIGN_TOP_LEFT, 0, 0);

      if (tile->kind != TileKind::HEADING) {
        tile->value = lv_label_create(box);
        lv_label_set_text(tile->value, "");
        lv_obj_set_style_text_font(tile->value, this->font_value_, 0);
        lv_obj_set_style_text_color(tile->value, lv_color_hex(COL_MUTED), 0);
        lv_obj_align(tile->value, LV_ALIGN_TOP_LEFT, 0, 24);
      }
      if (tile->kind == TileKind::LIGHT && w >= 2) {
        tile->slider = lv_slider_create(box);
        lv_slider_set_range(tile->slider, 0, 255);
        lv_obj_set_width(tile->slider, LV_PCT(92));
        lv_obj_align(tile->slider, LV_ALIGN_BOTTOM_MID, 0, -6);
        lv_obj_set_style_bg_color(tile->slider, lv_color_hex(0x000000), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(tile->slider, LV_OPA_20, LV_PART_MAIN);
        lv_obj_set_style_bg_color(tile->slider, lv_color_hex(COL_TEXT), LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(tile->slider, lv_color_hex(COL_TEXT), LV_PART_KNOB);
        lv_obj_set_style_height(tile->slider, 10, LV_PART_MAIN);
        lv_obj_add_event_cb(tile->slider, slider_released, LV_EVENT_RELEASED, tile);
      }
      this->tiles_.push_back(tile);
      if (!tile->entity.empty()) this->by_entity_.emplace(tile->entity, tile);
      this->paint_(*tile);
    }
    page_no++;
  }
  this->hash_ = root["id"] | "";
  ESP_LOGI(TAG, "layout %s: %d pages, %u tiles", this->hash_.c_str(), page_no, (unsigned) this->tiles_.size());
}

void HaPanelDisplay::paint_(Tile &tile) {
  if (tile.kind == TileKind::HEADING || tile.box == nullptr) return;
  bool lit = tile.on && (tile.kind == TileKind::LIGHT || tile.kind == TileKind::SWITCH);
  lv_obj_set_style_bg_color(tile.box, lv_color_hex(lit ? COL_ON : COL_TILE), 0);
  lv_obj_set_style_text_color(tile.name, lv_color_hex(lit ? COL_ON_TEXT : COL_TEXT), 0);
  if (tile.value) lv_obj_set_style_text_color(tile.value, lv_color_hex(lit ? COL_ON_TEXT : COL_MUTED), 0);
  if (tile.slider) {
    lv_obj_set_style_bg_color(tile.slider, lv_color_hex(lit ? COL_ON_TEXT : COL_TEXT), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(tile.slider, lv_color_hex(lit ? COL_ON_TEXT : COL_TEXT), LV_PART_KNOB);
  }
}

void HaPanelDisplay::set_state(const std::string &entity, const std::string &state, const std::string &attrs) {
  auto range = this->by_entity_.equal_range(entity);
  if (range.first == range.second) return;
  JsonDocument doc;
  if (!attrs.empty()) doc = json::parse_json(attrs);
  JsonObject a = doc.as<JsonObject>();
  for (auto it = range.first; it != range.second; ++it) {
    Tile &tile = *it->second;
    tile.on = state == "on";
    if (tile.value != nullptr) {
      std::string text;
      if (state == "unavailable" || state == "unknown") {
        text = "–";
      } else if (tile.kind == TileKind::SENSOR) {
        text = state;
        const char *unit = a["unit_of_measurement"] | "";
        if (*unit) text += std::string(" ") + unit;
      } else if (tile.kind == TileKind::SCENE) {
        text = "";
      } else if (tile.kind == TileKind::LIGHT && tile.on && a["brightness"].is<int>()) {
        int pct = ((int) a["brightness"] * 100 + 127) / 255;
        text = std::to_string(pct) + " %";
      } else {
        text = tile.on ? "An" : "Aus";
      }
      lv_label_set_text(tile.value, text.c_str());
    }
    if (tile.slider != nullptr && !lv_obj_has_state(tile.slider, LV_STATE_PRESSED)) {
      int b = tile.on ? (a["brightness"] | 255) : 0;
      lv_slider_set_value(tile.slider, b, LV_ANIM_OFF);
    }
    this->paint_(tile);
  }
}

}  // namespace hapanel
}  // namespace esphome
