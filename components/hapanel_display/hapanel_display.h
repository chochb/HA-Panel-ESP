// HA Panel ESP display: the tiles of a screen, built at runtime from the layout the HA Panel integration sends
// (API action `layout`), kept current by `state`, and reported back as actions (`on_action`).
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/components/font/font.h"
#include "lvgl.h"

namespace esphome {
namespace hapanel {

enum class TileKind { SWITCH, LIGHT, SENSOR, SCENE, HEADING };

struct Tile {
  std::string entity;
  TileKind kind{TileKind::SWITCH};
  lv_obj_t *box{nullptr};
  lv_obj_t *name{nullptr};
  lv_obj_t *value{nullptr};
  lv_obj_t *slider{nullptr};
  bool on{false};
};

class HaPanelDisplay : public Component {
 public:
  using ActionCallback = std::function<void(const std::string &, const std::string &, float)>;

  void set_fonts(font::Font *text, font::Font *value, font::Font *title) {
    this->font_text_ = text->get_lv_font();
    this->font_value_ = value->get_lv_font();
    this->font_title_ = title->get_lv_font();
  }
  void setup() override;
  float get_setup_priority() const override { return setup_priority::PROCESSOR; }

  /// One piece of a layout; the layout is built when the last piece (index == total - 1) arrives.
  void layout_chunk(const std::string &chunk, int index, int total);
  /// A new state for every tile that shows this entity. attrs is a JSON object (may be empty).
  void set_state(const std::string &entity, const std::string &state, const std::string &attrs);
  /// The layout's fingerprint (empty until one is shown); the integration skips sending an unchanged layout.
  const std::string &layout_hash() const { return this->hash_; }

  void add_on_action(ActionCallback &&cb) { this->callbacks_.push_back(std::move(cb)); }
  void fire(const std::string &entity, const std::string &action, float value);

 protected:
  void build_(const std::string &json);
  void show_message_(const char *text);
  void paint_(Tile &tile);

  const lv_font_t *font_text_{nullptr};
  const lv_font_t *font_value_{nullptr};
  const lv_font_t *font_title_{nullptr};
  std::string pending_;
  int expected_{0};
  int received_{0};
  std::string hash_;
  std::vector<Tile *> tiles_;
  std::multimap<std::string, Tile *> by_entity_;
  std::vector<std::vector<int32_t>> grids_;  // LVGL keeps pointers to grid descriptors: they must outlive the pages.
  std::vector<ActionCallback> callbacks_;
};

class ActionTrigger : public Trigger<std::string, std::string, float> {
 public:
  explicit ActionTrigger(HaPanelDisplay *parent) {
    parent->add_on_action(
        [this](const std::string &e, const std::string &a, float v) { this->trigger(e, a, v); });
  }
};

}  // namespace hapanel
}  // namespace esphome
