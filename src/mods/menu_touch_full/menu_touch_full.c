/* Guarded full-menu + Fn-menu + Belt + Highlight touch mod for Sony DSC-ZV1 (FW 2.01 = 29114_04.2021031701):
 * - Main menu (PAS_MenuListTab):
 *   * Tap top tabs (widget hit or seamless top column fallback) -> ViewSettingMenu sync + full header/tabs/rows refresh.
 *   * Tap any row -> 1-tap select & immediate enter (MT_KEY_ENTER or PAS_MenuListTab::openLevel2Popup).
 *   * Tap page dots or swipe left/right -> prev/next page/tab wraparound.
 *   * Tap bottom-right MENU back icon -> close menu (MT_KEY_MENU).
 * - Categorized submenus: hit-test the seven native row widgets on the current page.
 * - Level-2 inline popup (PAS_MenuListPopup):
 *   * Continuous vertical drag scroll & release swipe scroll (1..3 steps), updates view + 0x16c.
 *   * 1-tap row to apply + close, tap outside popup frame or bottom-right back icon to cancel.
 * - Fn function menu (ViewFnMenu, discovered via CmnForUseMultipleViewStatus + pViewManager, zero viewUnified4 relocs):
 *   * Continuous horizontal drag scroll & swipe on bottom select belt -> live wheel CCW/CW (1..3 steps).
 *   * Tap any of 12 PAS_BtnFnMenu grid cells -> shortest BFS focus jump (or ENTER if already focused).
 *   * Tap bottom select belt left/right/center or top liveview close area.
 * - Generic Select Belts (PAS_MenuSelectBelt / PAS_MenuDataSelectBelt / PAS_MenuSelectBeltZako):
 *   * Continuous vertical drag scroll, vertical/horizontal swipes, and direct item box tap.
 * - HighlightManager modal dialogs / quick selectors:
 *   * Tap highlighted item -> ENTER, tap adjacent item -> setHighlightPos + ENTER.
 */
#include <stdint.h>

#define MT_FULL_MAGIC   0x4d544632u /* "MTF2" */
#define MT_FULL_VERSION 3u
#ifndef MT_MAX_TABS
#define MT_MAX_TABS 7u
#endif
#define MT_MAX_PAGES 15u
#define MT_MAX_ROWS  6u

/* Verified Sony DSC-ZV1 FW 2.01 (29114_04.2021031701) reference-layout addresses (relocated via RLC1).
 * Ref bases: libObj.so @ 0x05d00000, viewUnified2.so @ 0x155e6000, CautionConfig.so @ 0x17000000. */
#ifdef A7C_WIDGET
#include "widget_a7c.h"
#elif defined(MT_VM_A7C)
#include "vm_a7c.h"
#else
#define MT_SYS_GET_INST      0x06329b95u /* libObj + 0x00629b95: WidgetSystem::sys_getInstance */
#define MT_GET_POS           0x06329e7du /* libObj + 0x00629e7d: WidgetSystem::getMousePosInFramebuffer */
#define MT_WGT_GET_LAYER     0x0632b8b9u /* libObj + 0x0062b8b9: WidgetSystem::getLayer */
#define MT_WGT_LOOKUP        0x06303683u /* libObj + 0x00603683: WidgetLayouter::getWidget */
#define MT_WGT_IS_HIT        0x06325ee5u /* libObj + 0x00625ee5: Widget::isHit */
#define MT_WGT_INH_MODE      0x0633f67du /* libObj + 0x0063f67d: WidgetBase::getInheritedMode */
#define MT_VIEW_ENTRY        0x06114301u /* libObj + 0x00414301: ViewBase::Entry (vtable[0]) */
#define MT_VIEW_GET_WGT      0x061147e9u /* libObj + 0x004147e9: ViewBase::getWidget(unsigned) */
#define MT_GRID_GET_ITEM     0x061134f9u /* libObj + 0x004134f9: GEN_GridList::getListItem(int) */
#define MT_HM_IS_VALID       0x06132d31u /* libObj + 0x00432d31: HighlightManager::isSlotValid */
#define MT_HM_SET_POS        0x0613369fu /* libObj + 0x0043369f: HighlightManager::setHighlightPos */
#define MT_HM_SLOT           0x0715bec8u /* libObj + 0x0145bec8: g_pHighlightManager */
#define MT_VIEW_MGR_SLOT     0x07191af4u /* libObj + 0x01491af4: pViewManager */
#define MT_EVMGR_SLOT        0x071919b8u /* libObj + 0x014919b8: g_pEvtMgr */
#define MT_OP_NEW            0x05e0a455u /* libObj + 0x0010a455: _Znwj@plt (Thumb veneer) */
#define MT_EV_CTOR           0x065a2d61u /* libObj + 0x008a2d61: Event::Event */
#define MT_EVMGR_PUSH        0x065a430du /* libObj + 0x008a430d: EventManager::push */

#define MT_VT_MENU_TAB       0x16150200u /* vu2    + 0x00b6a200: _ZTV15PAS_MenuListTab + 8 */
#define MT_VT_VIEW_SETTING   0x160f2200u /* vu2    + 0x00b0c200: _ZTV15ViewSettingMenu + 8 */
#define MT_MENU_BINDING      0x15ddaa7du /* vu2    + 0x007f4a7d: PAS_MenuListTab binding */
#define MT_MENU_REFRESH      0x15ddb169u /* vu2    + 0x007f5169: PAS_MenuListTab refreshRows */
#define MT_MENU_REFRESH_TABS 0x15ddb3c1u /* vu2    + 0x007f53c1: PAS_MenuListTab refreshTabsAndHeader */
#define MT_MENU_MAIN_STATE   0x15dd9b45u /* vu2    + 0x007f3b45: PAS_MenuListTab main_state */
#define MT_MENU_ENTER_SEL    0x15ddb72du /* vu2    + 0x007f572d: PAS_MenuListTab::openLevel2Popup */
#define MT_POPUP_OPEN        0x15deb1e1u /* vu2    + 0x008051e1: PAS_MenuListPopup::isOpen */
#define MT_POPUP_UP          0x15dda997u /* vu2    + 0x007f4997: PAS_MenuListTab::setPopupPrev */
#define MT_POPUP_DOWN        0x15dda9c1u /* vu2    + 0x007f49c1: PAS_MenuListTab::setPopupNext */
#define MT_POPUP_SET_ROW     0x15dec591u /* vu2    + 0x00806591: PAS_MenuListPopup::setFocusRow */
#define MT_POPUP_GET_COUNT   0x15deba65u /* vu2    + 0x00805a65: PAS_MenuListPopup::getItemCount */
#define MT_POPUP_APPLY       0x158bda99u /* vu2    + 0x002d7a99: ViewSettingMenu::applyPopup */
#define MT_VIEW_REFRESH_SEL  0x158b2bc3u /* vu2    + 0x002ccbc3: ViewSettingMenu::refreshSelected */
#define MT_VIEW_CLOSE_POPUP  0x158b5771u /* vu2    + 0x002cf771: ViewSettingMenu::closePopupView */
#define MT_FN_EXISTS         0x15b0a789u /* vu2    + 0x00524789: CmnForUseMultipleViewStatus::getFnMenuExistenceStatus */
#define MT_CHECK_FN_BTN      0x15dcd951u /* vu2    + 0x007e7951: Check_PAS_BtnFnMenu */
#define MT_CHECK_FN_BELT     0x15df61adu /* vu2    + 0x008101ad: Check_PAS_MenuSelectBeltFn */
#define MT_CAST_BELT         0x15e191c9u /* vu2    + 0x008331c9: PAS_MenuSelectBelt::cast */
#define MT_CAST_DATA_BELT    0x15dd87a1u /* vu2    + 0x007f27a1: PAS_MenuDataSelectBelt::cast */
#define MT_CAST_ZAKO_BELT    0x15dbd681u /* vu2    + 0x007d7681: PAS_MenuSelectBeltZako::cast */

#define MT_VT_SETTING_NODE   0x17e97228u /* cc     + 0x00e97228: _ZTV18CmnViewSettingNode + 8 */
#define MT_NODE_SEL_INDEX    0x17abba29u /* cc     + 0x00abba29: getSRNumSelectedItem */
#define MT_NODE_IDX_CHILD    0x17abb9c5u /* cc     + 0x00abb9c5: getSubItemBySRNum */
#define MT_NODE_SET_SEL_IDX  0x17abbefbu /* cc     + 0x00abbefb: setItemSelectedBySRNum */
#endif

/* Physical key & dial event IDs (common XR FW key table). */
#define MT_KEY_ENTER         0x15010042u
#define MT_KEY_UP            0x15010052u
#define MT_KEY_DOWN          0x15010062u
#define MT_KEY_RIGHT         0x15010072u
#define MT_KEY_LEFT          0x15010082u
#define MT_KEY_WHEEL_CW      0x15010092u
#define MT_KEY_WHEEL_CCW     0x150100a2u
#define MT_KEY_MENU          0x150100f2u
#define MT_KEY_GUIDE         0x150100e2u
#define MT_KEY_TELE          0x15010202u
#define MT_KEY_WIDE          0x15010212u
#if defined(A7C_WIDGET) && A7C_WIDGET == 203
#define MT_SINGLE VU(0xb115a8)
#define MT_ZOOM VU(0xb82958)
#elif defined(MT_VM_A7C)
#define MT_SINGLE VU(0xb14698)
#define MT_ZOOM VU(0xb81658)
#else
#define MT_SINGLE 0x160f3788u
#define MT_ZOOM 0x161601b8u
#endif

#define MT_FN_BELT_ID        0xe22901f2u
#define MT_BELT_SEL_ID       0xdcaeb587u
#define MT_BELT_DATA_ID      0x3d0f068eu
#define MT_FN_EMPTY_SLOT     0xffffff1fu /* -225 */

#define MT_MODE_NONE         0u
#define MT_MODE_MAIN         1u
#define MT_MODE_POPUP        2u
#define MT_MODE_FN           3u
#define MT_MODE_HM           4u
#define MT_MODE_BELT         5u
#define MT_MODE_CATEGORY     6u
#define MT_MODE_CAT_POPUP    7u
#define MT_MODE_BACK_ONLY    8u
#define MT_MODE_SINGLE       9u
#define MT_MODE_ZOOM         10u
#define MT_CAT_ID            0xdabd8bcbu /* ViewSettingMenu + literal at vu2:2ccd00 */
#ifndef MT_VM_A7C
#define MT_CHECK_CAT         0x15e3499du
#define MT_CAT_INIT          0x15e349a9u
#define MT_CAT_UP            0x15e34765u
#define MT_CAT_DOWN          0x15e347b1u
#endif
#define MT_COOLDOWN_SHORT    55u
#define MT_COOLDOWN_MOVE     80u
#define MT_COOLDOWN_LONG     140u

struct mt_point {
    float x;
    float y;
};

struct mt_full_state {
    uint32_t magic;                  /* 0x00 */
    uint32_t version;                /* 0x04 */
    uint32_t enabled;                /* 0x08 */
    uint32_t reserved_count;         /* 0x0c */
    uint32_t inflight;               /* 0x10 */
    uint32_t reserved_fields[5];     /* 0x14 */
    uint32_t last_err;               /* 0x28 */
    int32_t  press_x;                /* 0x2c */
    int32_t  press_y;                /* 0x30 */
    uint32_t press_valid;            /* 0x34 */
    uint32_t press_mode;             /* 0x38 */
    uint32_t cooldown_until_ms;      /* 0x3c */
    uint32_t press_time_ms;          /* 0x40 */
    int32_t  drag_last_x;            /* 0x44 */
    int32_t  drag_last_y;            /* 0x48 */
    uint32_t drag_max_delta;         /* 0x4c */
    uint32_t drag_fired;             /* 0x50 */
    uint32_t reserved_fn[2];         /* 0x54 */
    uint32_t popup_cooldown_until_ms;/* 0x5c */
    uint32_t contact[2], active, first[2], multi, sequence;
    uint32_t gesture_id, last_step, opening;
    int span, cx, cy;
    uint8_t reserved[576-13*4];
};

#ifdef ZV1_NATIVE
static volatile struct mt_full_state native_state;
#define MT_STATE (&native_state)
#else
extern uint8_t __smod_bss[] __attribute__((visibility("hidden")));
#define MT_STATE ((volatile struct mt_full_state *)__smod_bss)
#endif
_Static_assert(sizeof(struct mt_full_state) == 672u, "MTF2 v3 state layout");

extern uint32_t mt_original_release(void *, void *) __attribute__((visibility("hidden")));
extern uint32_t mt_original_press(void *, void *) __attribute__((visibility("hidden")));
extern uint32_t mt_original_move(void *, void *) __attribute__((visibility("hidden")));

static inline uint32_t rd32(uint32_t addr, unsigned off) {
    return *(const volatile uint32_t *)(addr + off);
}

static inline unsigned rd8(uint32_t addr, unsigned off) {
    return *(const volatile uint8_t *)(addr + off);
}

static inline float rd_f32(uint32_t addr, unsigned off) {
    return *(const volatile float *)(addr + off);
}

static inline uint32_t primary_widget_system(void) {
    uint32_t (*get_instance)(void) = (void *)MT_SYS_GET_INST;
    return get_instance();
}

struct mt_timespec {
    int32_t tv_sec;
    int32_t tv_nsec;
};

static uint32_t get_mono_ms(void) {
    struct mt_timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 0;
    register long r0 __asm__("r0") = 1;
    register long r1 __asm__("r1") = (long)&ts;
    register long r7 __asm__("r7") = 263;
    __asm__ volatile("svc 0" : "+r"(r0) : "r"(r1), "r"(r7) : "memory", "cc");
    if (r0 != 0) {
        return 0u;
    }
    uint32_t sec_ms = (uint32_t)ts.tv_sec * 1000u;
    uint32_t nsec_ms = (uint32_t)(((uint64_t)(uint32_t)ts.tv_nsec * 4295ull) >> 32);
    uint32_t ms = sec_ms + nsec_ms;
    return ms ? ms : 1u;
}

static int in_cooldown(volatile struct mt_full_state *s, uint32_t now_ms) {
    uint32_t until = s->cooldown_until_ms;
    if (!now_ms || !until) {
        return 0;
    }
    if ((int32_t)(now_ms - until) < 0) {
        return 1;
    }
    s->cooldown_until_ms = 0u;
    return 0;
}

static void arm_cooldown(volatile struct mt_full_state *s, uint32_t now_ms, uint32_t dur_ms) {
    if (now_ms) {
        uint32_t until = now_ms + dur_ms;
        s->cooldown_until_ms = until ? until : 1u;
    }
}

static int iabs(int v) {
    return v < 0 ? -v : v;
}

/* Only the input thread sees slot 1. Publish a consistent pair to the UI;
 * never traverse the ViewManager from the input callback. Keep final positions
 * through release because the UI queue can lag behind both fingers. */
#ifndef A7C_WIDGET
extern uint32_t mt_original_input(int, const uint32_t *);
uint32_t mt_input(int id, const uint32_t *e) {
    volatile struct mt_full_state *s = MT_STATE;
    __sync_fetch_and_add(&s->inflight, 1u);
#ifdef ZV1_WIDGET
    /* The first contact is already queued when widget_press initialises the UI. */
    if (e && e[0] == 0x11013001u) {
#else
    if (s->magic == MT_FULL_MAGIC && s->enabled == 2 && e && e[0] == 0x11013001u) {
#endif
        unsigned slot = e[4] & 15u, down = e[2] & 0x7fffffffu;
        if (slot < 2 && down <= 1) {
            unsigned bit = 1u << slot;
            s->sequence++;
            __sync_synchronize();
            if (!down) s->active &= ~bit;
            else if ((e[1] >> 16) < 640 && (e[1] & 65535) < 480) {
                if (!s->active || (!slot && e[2] == 1 && (s->active & 1))) {
                    s->active = s->multi = 0;
                }
                /* Freeze the last pair when the first finger lifts. */
                if (!s->multi || s->active == 3 || !(s->active & bit))
                    s->contact[slot] = e[1];
                if ((s->active | bit) == 3 && s->active != 3) {
                    s->first[0] = s->contact[0];
                    s->first[1] = s->contact[1];
                    s->multi = s->sequence;
                }
                s->active |= bit;
            }
            __sync_synchronize();
            s->sequence++;
        }
    }
    uint32_t result = mt_original_input(id, e);
    __sync_fetch_and_sub(&s->inflight, 1u);
    return result;
}
#endif

static float fabs_f(float v) {
    return v < 0.0f ? -v : v;
}

static unsigned udiv_small(unsigned num, unsigned den) {
    unsigned q = 0u;
    while (num >= den) {
        num -= den;
        q++;
    }
    return q;
}

static uint32_t find_setting_menu_view(uint32_t menu) {
    uint32_t vid = menu ? rd32(menu, 0x14cu) : 0u;
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0u);
    if (!vm) {
        return 0u;
    }
    int cnt = (int)rd32(vm, 0u);
    uint32_t entries = rd32(vm, 0x20u);
    if (!entries || cnt <= 0 || cnt > 128) {
        return 0u;
    }
    for (int i = 0; i < cnt; i++) {
        uint32_t ent = entries + (uint32_t)i * 16u;
        uint32_t vwrap = rd32(ent, 4u);
        if (!vwrap || (menu && rd32(ent, 8u) != vid)) {
            continue;
        }
        if (rd32(vwrap, 0u) == MT_VT_VIEW_SETTING) {
            return vwrap;
        }
        if (!menu) continue; /* no matching widget ID to validate an indirect entry */
        uint32_t inner = rd32(vwrap, 0x18u);
        if (inner >= 0x10000u && !(inner & 3u) && rd32(inner, 0u) == MT_VT_VIEW_SETTING) {
            return inner;
        }
    }
    return 0u;
}

static int node_get_child_count(uint32_t node, uint32_t *out_cnt) {
    if (!node || !rd32(node, 0u)) {
        return 0;
    }
    uint32_t vtbl = rd32(node, 0u);
    int (*get_cnt)(uint32_t, uint32_t *, uint32_t) = (void *)rd32(vtbl, 0x10u);
    if (!get_cnt) {
        return 0;
    }
    uint32_t cnt = 0u;
    if (get_cnt(node, &cnt, 0u) != 1) {
        return 0;
    }
    if (out_cnt) {
        *out_cnt = cnt;
    }
    return 1;
}

static int view_has_setting_node(uint32_t view) {
    if (!view || !rd32(view, 0x1b0u) || !rd32(view, 0x17cu) || !rd32(view, 0x15cu)) {
        return 0;
    }
    return 1;
}

static void sync_refresh_view(uint32_t menu, int full_tabs, int apply_tab) {
    uint32_t view = find_setting_menu_view(menu);
    if (view && view_has_setting_node(view)) {
        uint32_t root = rd32(view, 0x1b0u);
        uint32_t tab_sel = 0u;
        int (*sel_idx)(uint32_t, uint32_t *) = (void *)MT_NODE_SEL_INDEX;
        int (*idx_child)(uint32_t, uint32_t, uint32_t *) = (void *)MT_NODE_IDX_CHILD;
        void (*apply_popup)(uint32_t, uint32_t, uint32_t) = (void *)MT_POPUP_APPLY;
        void (*refresh_sel)(uint32_t) = (void *)MT_VIEW_REFRESH_SEL;
        void (*close_popup_v)(uint32_t) = (void *)MT_VIEW_CLOSE_POPUP;

        if (root && sel_idx(root, &tab_sel) == 1 && tab_sel >= 1u && tab_sel <= MT_MAX_TABS) {
            if (full_tabs) {
                uint32_t tab_node = 0u, pages = 0u, page_sel = 0u;
                if (idx_child(root, tab_sel, &tab_node) == 1 && tab_node &&
                    node_get_child_count(tab_node, &pages) && pages >= 1u && pages <= MT_MAX_PAGES &&
                    sel_idx(tab_node, &page_sel) == 1 && page_sel >= 1u && page_sel <= pages) {
                    apply_popup(view, page_sel, tab_sel);
                }
            }
            refresh_sel(view);
            if (apply_tab && !rd8(view, 0x49cu)) {
                close_popup_v(view);
            }
        }
    }
    void (*binding)(uint32_t) = (void *)MT_MENU_BINDING;
    void (*refresh)(uint32_t, uint32_t) = (void *)MT_MENU_REFRESH;
    if (full_tabs) {
        binding(menu);
        void (*refresh_tabs)(uint32_t) = (void *)MT_MENU_REFRESH_TABS;
        refresh_tabs(menu);
    }
    refresh(menu, 0u);
}

static void push_async_event(uint32_t event_id, uint8_t ev_type) {
    uint32_t mgr = rd32(MT_EVMGR_SLOT, 0u);
    if (!mgr || !event_id) {
        return;
    }
    void *(*op_new)(uint32_t) = (void *)MT_OP_NEW;
    void (*ev_ctor)(void *, uint32_t, uint8_t, uint8_t) = (void *)MT_EV_CTOR;
    void (*evmgr_push)(uint32_t, void *, uint32_t) = (void *)MT_EVMGR_PUSH;
    void *ev = op_new(16u);
    if (!ev) {
        return;
    }
    ev_ctor(ev, event_id, ev_type, 1u);
    evmgr_push(mgr, ev, 1u);
}

static uint32_t mt_find_belt(uint32_t *out_grid, uint32_t *out_kind) {
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0u);
    if (!vm) {
        return 0u;
    }
    int cnt = (int)rd32(vm, 0u);
    uint32_t entries = rd32(vm, 0x20u);
    if (!entries || cnt <= 0 || cnt > 128) {
        return 0u;
    }

    uint32_t (*view_get_wgt)(uint32_t, uint32_t) = (void *)MT_VIEW_GET_WGT;
    int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
    uint32_t (*cast_belt)(uint32_t) = (void *)MT_CAST_BELT;
    uint32_t (*cast_zako)(uint32_t) = (void *)MT_CAST_ZAKO_BELT;
    uint32_t (*cast_data)(uint32_t) = (void *)MT_CAST_DATA_BELT;

    for (int i = cnt - 1; i >= 0; i--) {
        uint32_t ent = entries + (uint32_t)i * 16u;
        uint32_t vwrap = rd32(ent, 4u);
        if (!vwrap) {
            continue;
        }
        uint32_t vtbl = rd32(vwrap, 0u);
        if (!vtbl || rd32(vtbl, 0u) != MT_VIEW_ENTRY) {
            continue;
        }

        uint32_t belt = 0u;
        uint32_t kind = 0u;
        uint32_t w = view_get_wgt(vwrap, MT_BELT_SEL_ID);
        if (w) {
            belt = cast_belt(w);
            if (!belt) {
                belt = cast_zako(w);
            }
            if (belt) {
                kind = 1u;
            }
        }
        if (!belt) {
            w = view_get_wgt(vwrap, MT_BELT_DATA_ID);
            if (w) {
                belt = cast_data(w);
                if (belt) {
                    kind = 2u;
                }
            }
        }
        if (!belt) {
            continue;
        }

        if (inh_mode(belt) > 2 || inh_mode(belt + 0x410u) > 2 || inh_mode(belt + 0x808u) > 2) {
            continue;
        }
        uint32_t item_num = rd32(belt, 0xb28u);
        int32_t c_start = (int32_t)rd32(belt, 0xb4cu);
        int32_t c_end = (int32_t)rd32(belt, 0xb50u);
        if (item_num < 1u || item_num > 256u || c_start >= c_end || (c_end - c_start) > 64) {
            continue;
        }
        if (out_grid) {
            *out_grid = belt + 0x808u;
        }
        if (out_kind) {
            *out_kind = kind;
        }
        return belt;
    }
    return 0u;
}

static int mt_hm_get_active(uint32_t *out_hm, uint32_t *out_slot, uint32_t *out_items,
                              uint32_t *out_cnt, uint32_t *out_sel) {
    uint32_t hm = rd32(MT_HM_SLOT, 0u);
    if (!hm || !rd8(hm, 0x2cu)) {
        return 0;
    }
    int32_t slot = (int32_t)rd32(hm, 0x20u);
    int32_t max_slots = (int32_t)rd32(hm, 0x24u);
    uint32_t slot_arr = rd32(hm, 0x1cu);
    if (!slot_arr || slot < 0 || max_slots < 1 || max_slots > 64 || slot >= max_slots) {
        return 0;
    }
    uint32_t slot_ent = slot_arr + (uint32_t)slot * 32u;
    if (rd8(slot_ent, 0x1du) != 0u) {
        return 0;
    }
    int (*is_valid)(uint32_t, int32_t) = (void *)MT_HM_IS_VALID;
    if (!is_valid(hm, slot)) {
        return 0;
    }
    uint32_t items = rd32(hm, 0xcu);
    uint32_t cnt = rd32(hm, 0x10u);
    int32_t sel = (int32_t)rd32(hm, 0x14u);
    if (!items || cnt < 1u || cnt > 150u || sel < 0 || (uint32_t)sel >= cnt) {
        return 0;
    }
    uint32_t sel_ent = items + (uint32_t)sel * 0x2cu;
    if (rd32(sel_ent, 0u) != rd32(slot_ent, 8u) || rd32(sel_ent, 4u) != rd32(slot_ent, 0xcu)) {
        return 0;
    }
    uint32_t err = ~0u;
    uint32_t (*lookup)(uint32_t, uint32_t, uint32_t, uint32_t *) = (void *)MT_WGT_LOOKUP;
    uint32_t wgt = lookup(rd32(slot_ent, 0u), rd32(slot_ent, 4u), rd32(slot_ent, 8u), &err);
    if (err || !wgt) {
        return 0;
    }
    int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
    if (inh_mode(wgt) > 2) {
        return 0;
    }
    if (out_hm) *out_hm = hm;
    if (out_slot) *out_slot = (uint32_t)slot;
    if (out_items) *out_items = items;
    if (out_cnt) *out_cnt = cnt;
    if (out_sel) *out_sel = (uint32_t)sel;
    return 1;
}

static int keyboard_active(void) {
#ifdef ZV1_NATIVE
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0);
    if (!vm) return 0;
    uint32_t n = rd32(vm, 0), entries = rd32(vm, 32);
    if (!entries || !n || n > 128) return 0;
    uint32_t v = 0;
    while (n && !v) v = rd32(entries + (--n)*16, 4);
    if (!v) return 0;
    uint32_t vt = rd32(v, 0);
    if (!vt || rd32(vt, 0) != MT_VIEW_ENTRY) return 0;
    /* viewUnified4 is demand-loaded: ViewGenKeyboard and ViewKeyboard. */
#ifdef A7C_WIDGET
    if (a7c_view_matches(vt, A7_PREFIX)) return 2; /* viewUnified3: file name editor */
    return a7c_view_matches(vt, A7_GEN_KEYBOARD) || a7c_view_matches(vt, A7_KEYBOARD);
#else
    uint32_t gen = vt - 0x304128u, kb = vt - 0x305068u;
    return (!(gen & 4095u) && rd32(vt, 32) == gen + 0x229bf1u &&
            rd32(vt, 36) == gen + 0x229c2du) ||
           (!(kb & 4095u) && rd32(vt, 32) == kb + 0x23a099u &&
            rd32(vt, 36) == kb + 0x23a10du);
#endif
#else
    return 0;
#endif
}

static int mt_hm_tap(int16_t x, int16_t y, int dx, int dy, uint32_t now_ms, volatile struct mt_full_state *s) {
    if (s->drag_max_delta > 17u || iabs(dx) > 17 || iabs(dy) > 17) {
        return 0;
    }
    uint32_t hm = 0u, slot = 0u, items = 0u, cnt = 0u, sel = 0u;
    if (!mt_hm_get_active(&hm, &slot, &items, &cnt, &sel)) {
        return 0;
    }
    float fx = (float)x, fy = (float)y;
    int exact = -1, near = -1;
    float best_exact = 1.0e9f, best_near = 1.0e9f;
    for (unsigned i = 0; i < cnt; i++) {
        uint32_t it = items + i * 0x2cu;
        float rx = rd_f32(it, 8u), ry = rd_f32(it, 12u);
        float rw = rd_f32(it, 16u), rh = rd_f32(it, 20u);
        if (rw < 12.0f || rw > 640.0f || rh < 12.0f || rh > 480.0f) continue;
        if (rx < -16.0f || rx > 640.0f || ry < -16.0f || ry > 480.0f) continue;
        float cx = rx + rw * 0.5f, cy = ry + rh * 0.5f;
        float d2 = (fx - cx) * (fx - cx) + (fy - cy) * (fy - cy);
        if (fx >= rx && fx <= rx + rw && fy >= ry && fy <= ry + rh) {
            if (exact < 0 || d2 < best_exact) {
                best_exact = d2;
                exact = (int)i;
            }
        } else if (fx >= rx - 8.0f && fx <= rx + rw + 8.0f &&
                   fy >= ry - 8.0f && fy <= ry + rh + 8.0f) {
            if (near < 0 || d2 < best_near) {
                best_near = d2;
                near = (int)i;
            }
        }
    }
    int keyboard = keyboard_active();
    int chosen = (exact >= 0 || keyboard) ? exact : near;
    if (chosen < 0) {
        return 0;
    }
    uint32_t c_it = items + (uint32_t)chosen * 0x2cu;
    uint32_t c_grp = rd32(c_it, 0u);
    uint32_t c_id = rd32(c_it, 4u);
    if ((uint32_t)chosen != sel) {
        void (*hm_set_pos)(uint32_t, uint32_t, uint32_t, uint32_t) = (void *)MT_HM_SET_POS;
        hm_set_pos(hm, slot, c_grp, c_id);
        /* Never confirm the old item if setHighlightPos failed. */
        if (rd32(hm, 0x14u) != (uint32_t)chosen) return 1;
    }
    if (keyboard) {
        uint32_t current, current_slot, current_items, current_sel;
        if (!keyboard_active() || !mt_hm_get_active(&current, &current_slot, &current_items, 0, &current_sel) ||
            current != hm || current_slot != slot || current_items != items ||
            current_sel != (uint32_t)chosen || rd32(c_it, 0) != c_grp || rd32(c_it, 4) != c_id)
            return 1;
    }
    push_async_event(MT_KEY_ENTER, 4u);
    /* Keyboard keys commit on centre release. */
    if (keyboard) push_async_event(MT_KEY_ENTER - 1u, 4u);
    arm_cooldown(s, now_ms, keyboard ? MT_COOLDOWN_SHORT : MT_COOLDOWN_LONG);
    return 1;
}

static const uint32_t fn_btn_ids[12] = {
    0xa50e7508u, 0x0267006du, 0x5fbf8bd2u, 0xbd181737u, 0x2fac4774u, 0x8d04d2d9u,
    0xea5d5e3eu, 0x47b5e9a3u, 0xba4a19e0u, 0x17a2a545u, 0xb8b7006du, 0x441c006du,
};

static uint32_t find_fn_menu_view(uint32_t *out_belt) {
    *out_belt = 0;
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0u);
    if (!vm) {
        return 0u;
    }
    int cnt = (int)rd32(vm, 0u);
    uint32_t entries = rd32(vm, 0x20u);
    if (!entries || cnt <= 0 || cnt > 128) {
        return 0u;
    }
    uint32_t (*view_get_wgt)(uint32_t, uint32_t) = (void *)MT_VIEW_GET_WGT;
    uint32_t (*check_belt)(uint32_t) = (void *)MT_CHECK_FN_BELT;

    for (int i = cnt - 1; i >= 0; i--) {
        uint32_t ent = entries + (uint32_t)i * 16u;
        uint32_t vwrap = rd32(ent, 4u);
        if (!vwrap) {
            continue;
        }
        uint32_t vtbl = rd32(vwrap, 0u);
        if (!vtbl || rd32(vtbl, 0u) != MT_VIEW_ENTRY) {
#ifdef ZV1_NATIVE
            return 0;
#else
            continue;
#endif
        }
#ifdef A7C_WIDGET
        if (!a7c_view_matches(vtbl, A7_FN)) return 0;
#elif !defined(MT_VM_A7C)
        /* FW 2.01 ViewFnMenu ctor and two view-local virtual methods.
         * The grid can be ready before the selection belt is populated. */
        uint32_t base = vtbl - 0x302498u;
        if ((base & 4095u) || rd32(vtbl, 32) != base + 0x204bb9u ||
            rd32(vtbl, 36) != base + 0x204c35u) {
#ifdef ZV1_NATIVE
            return 0; /* Never forward taps through a foreground submenu. */
#else
            continue;
#endif
        }
#endif
        uint32_t w = view_get_wgt(vwrap, MT_FN_BELT_ID);
        if (!w) {
#if !defined(MT_VM_A7C) || defined(A7C_WIDGET)
            *out_belt = 0;
            return vwrap;
#else
            continue;
#endif
        }
        uint32_t b = check_belt(w);
#ifdef ZV1_NATIVE
        if (b && rd32(vwrap, 0x178u) == b) *out_belt = b;
        return vwrap;
#else
        if (b && (rd32(vwrap, 0x178u) == b || !rd32(vwrap, 0x178u))) {
            if (out_belt) {
                *out_belt = b;
            }
            return vwrap;
        }
#endif
    }
    return 0u;
}

static int fn_slot_enabled(uint32_t fn_view, unsigned slot) {
    return slot < 12u && rd32(fn_view, 0x2ccu + slot * 8u) != MT_FN_EMPTY_SLOT;
}

static unsigned fn_next_slot(uint32_t fn_view, unsigned slot, unsigned dir) {
    for (unsigned guard = 0; guard < 12u; guard++) {
        if (dir == 0u) {
            slot = (slot == 11u) ? 0u : (slot + 1u);
        } else if (dir == 1u) {
            slot = (slot == 0u) ? 11u : (slot - 1u);
        } else if (dir == 2u) {
            if (slot == 11u) slot = 0u;
            else if (slot <= 5u) slot += 6u;
            else slot -= 5u;
        } else {
            if (slot == 0u) slot = 11u;
            else if (slot > 5u) slot -= 6u;
            else slot += 5u;
        }
        if (fn_slot_enabled(fn_view, slot)) {
            return slot;
        }
    }
    return slot;
}

static unsigned fn_bfs_push(uint32_t fn_view, unsigned src, unsigned dst) {
    static const uint32_t dir_ev[4] = {MT_KEY_RIGHT, MT_KEY_LEFT, MT_KEY_DOWN, MT_KEY_UP};
    uint8_t prev_node[12];
    uint8_t prev_dir[12];
    uint8_t queue[12];
    for (unsigned k = 0; k < 12u; k++) {
        prev_node[k] = 0xffu;
        prev_dir[k] = 0u;
    }
    unsigned qh = 0u, qt = 0u;
    prev_node[src] = (uint8_t)src;
    queue[qt++] = (uint8_t)src;
    while (qh < qt) {
        unsigned u = queue[qh++];
        if (u == dst) break;
        for (unsigned d = 0; d < 4u; d++) {
            unsigned v = fn_next_slot(fn_view, u, d);
            if (v < 12u && prev_node[v] == 0xffu) {
                prev_node[v] = (uint8_t)u;
                prev_dir[v] = (uint8_t)d;
                queue[qt++] = (uint8_t)v;
            }
        }
    }
    if (prev_node[dst] == 0xffu) {
        return 0u;
    }
    uint8_t path[12];
    unsigned len = 0u;
    unsigned cur = dst;
    while (cur != src && len < 12u) {
        path[len++] = prev_dir[cur];
        cur = prev_node[cur];
    }
    for (unsigned k = len; k > 0u; k--) {
        push_async_event(dir_ev[path[k - 1u]], 4u);
    }
    return len;
}

/* viewUnified3 is demand-loaded. Match ViewFtpFunction by its relocated
 * ViewBase entry and both local virtual methods, without pinning the DSO. */
static uint32_t ftp_view(void) {
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0u);
    if (!vm) return 0;
    uint32_t n = rd32(vm, 0), entries = rd32(vm, 32);
    if (!n || n > 128 || !entries) return 0;
    uint32_t v = 0;
    while (n && !v) v = rd32(entries + (--n) * 16u, 4);
    if (!v) return 0;
    uint32_t vt = rd32(v, 0), base = vt - 0xe47c8u;
    if (vt < 0xe47c8u || (base & 4095u) || rd32(vt, 0) != MT_VIEW_ENTRY) return 0;
#if defined(A7C_WIDGET) && A7C_WIDGET == 203
    uint32_t fn = base + 0x9881du;
#elif defined(MT_VM_A7C)
    uint32_t fn = base + 0x986e1u;
#else
    uint32_t fn = base + 0x980e5u;
#endif
    return rd32(vt, 32) == fn && rd32(vt, 36) == fn + 0x34u ? v : 0;
}

static uint32_t find_category(uint32_t tab) {
    uint32_t (*get_widget)(uint32_t, uint32_t) = (void *)MT_VIEW_GET_WGT;
    uint32_t (*check)(uint32_t) = (void *)MT_CHECK_CAT;
    int (*inherited)(uint32_t) = (void *)MT_WGT_INH_MODE;
    /* Entering a category removes both widgets from the main tab's layout. */
    uint32_t view = find_setting_menu_view(tab);
    int ftp = !view && !tab;
    if (ftp) view = ftp_view();
    if (!view || (!ftp && !rd32(view, 0x1b4u))) return 0u;
    uint32_t w = get_widget(view, MT_CAT_ID);
    if (!w || !check(w) || rd32(w, 0x1cu) != w ||
        rd8(w, 0x21u) != 2u || inherited(w) > 2) return 0u;
    uint32_t root = rd32(w, 0x12a08u);
    return root && root == rd32(view, ftp ? 0x164u : 0x1b4u) ? w : 0u;
}

static uint32_t foreground_mode(void) {
    uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0);
    if (!vm) return 0;
    uint32_t n = rd32(vm, 0), entries = rd32(vm, 32);
    if (!entries || n > 128) return 0;
    while (n) {
        uint32_t v = rd32(entries + (--n)*16, 4);
        if (!v) continue;
        uint32_t vt = rd32(v, 0);
        if (vt == MT_SINGLE) return MT_MODE_SINGLE;
        if (vt == MT_ZOOM) return MT_MODE_ZOOM;
#ifdef A7C_WIDGET
        if (vt && rd32(vt, 0) == MT_VIEW_ENTRY &&
            (a7c_view_matches(vt, A7_SERVER) || a7c_view_matches(vt, A7_DELETE_SINGLE) ||
             a7c_view_matches(vt, A7_DELETE_INDEX) || a7c_view_matches(vt, A7_DELETE_CONFIRM)))
            return MT_MODE_BACK_ONLY;
#elif !defined(MT_VM_A7C)
        /* viewUnified5: DeleteThis4Single, DeleteThis4Index, Confirm4Index. */
        if (vt && rd32(vt, 0) == MT_VIEW_ENTRY) {
            uint32_t fn = rd32(vt, 32);
#ifdef ZV1_NATIVE
            /* The server list has its own view, even when the VM cannot
             * draw a profile. Only allow the native MENU return there. */
            uint32_t vu3 = vt - 0xe5e30u;
            if (!(vu3 & 4095u) && fn == vu3 + 0xb719du &&
                rd32(vt, 36) == vu3 + 0xb71d1u) return MT_MODE_BACK_ONLY;
#endif
            if (((!( (vt - 0xba088u) & 4095u) && fn == vt - 0xba088u + 0x8325du) ||
                 (!((vt - 0xb99a8u) & 4095u) && fn == vt - 0xb99a8u + 0x8093du) ||
                 (!((vt - 0xba470u) & 4095u) && fn == vt - 0xba470u + 0x86559u)) &&
                rd32(vt, 36) == fn + 52) return MT_MODE_BACK_ONLY;
        }
#endif
        break;
    }
    return 0;
}

static uint32_t detect_touch_mode(uint32_t *out_menu) {
    if (out_menu) *out_menu = 0u;
    uint32_t sys = primary_widget_system();
    if (sys) {
        static const uint32_t modal_layers[4] = {
            0xb692d1ecu, 0x99006badu, 0xd4b3a84cu, 0xc36e21a8u,
        };
        uint32_t (*get_layer)(uint32_t, const uint32_t *) = (void *)MT_WGT_GET_LAYER;
        for (unsigned k = 0; k < 4u; k++) {
            uint32_t layer = get_layer(sys, &modal_layers[k]);
            if (layer && rd32(layer, 0u)) {
                uint32_t (*fn0)(uint32_t) = (void *)rd32(rd32(layer, 0u), 0u);
                if (fn0 && fn0(layer)) {
                    /* A foreground dialog must never fall through to the tab behind it. */
                    return mt_hm_get_active(0, 0, 0, 0, 0) ? MT_MODE_HM : MT_MODE_BACK_ONLY;
                }
            }
        }
    }

    uint32_t front = foreground_mode();
    if (front == MT_MODE_BACK_ONLY) return front;
#ifdef ZV1_NATIVE
    /* The FW existence flag can lag the view. Identify the top view directly. */
    uint32_t fn_belt;
    if (find_fn_menu_view(&fn_belt)) return MT_MODE_FN;
#endif
    uint32_t err = ~0u;
    uint32_t (*lookup)(uint32_t, uint32_t, uint32_t, uint32_t *) = (void *)MT_WGT_LOOKUP;
    uint32_t menu = lookup(0xaadca2c7u, 0xdfdc8dddu, 0xa056f604u, &err);
    int menu_active = (!err && menu && rd32(menu, 0u) == MT_VT_MENU_TAB && rd32(menu, 0x1cu) == menu);
    uint32_t tab = menu_active ? menu : 0u;
    if (menu_active) {
        int (*inherited_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
        if (rd8(menu, 0x21u) != 2u || inherited_mode(menu) > 2) {
            menu_active = 0;
        }
    }
    if (out_menu) {
        *out_menu = menu_active ? menu : 0u;
    }
    if (menu_active) {
        int (*popup_open)(uint32_t) = (void *)MT_POPUP_OPEN;
        if (popup_open(menu + 0xfb20u)) {
            return MT_MODE_POPUP;
        }
        int (*main_state)(uint32_t) = (void *)MT_MENU_MAIN_STATE;
        uint32_t view = find_setting_menu_view(menu);
        if (main_state(menu) && !(view && rd8(view, 0x1c8u))) {
            return MT_MODE_MAIN;
        }
    }
    uint32_t cat = find_category(tab);
    if (cat) {
        if (out_menu) *out_menu = cat;
        int (*popup_open)(uint32_t) = (void *)MT_POPUP_OPEN;
        return popup_open(cat + 0xbe60u) ? MT_MODE_CAT_POPUP : MT_MODE_CATEGORY;
    }
    if (menu_active) {
        return mt_hm_get_active(0, 0, 0, 0, 0) ? MT_MODE_HM : MT_MODE_BACK_ONLY;
    }

#ifndef ZV1_NATIVE
    int (*fn_exists)(void) = (void *)MT_FN_EXISTS;
    if (fn_exists()) {
        uint32_t belt = 0u;
        uint32_t fn_view = find_fn_menu_view(&belt);
        if (fn_view) {
            int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
            /* Only a foreground Fn grid outranks an active option list. */
            uint32_t vm = rd32(MT_VIEW_MGR_SLOT, 0);
            if (!vm) return MT_MODE_NONE;
            uint32_t n = rd32(vm, 0), entries = rd32(vm, 32);
            if (!n || n > 128 || !entries) return MT_MODE_NONE;
            uint32_t top = rd32(entries + (n - 1u) * 16u, 4);
            if (top != fn_view && mt_find_belt(0, 0)) return MT_MODE_BELT;
            if (belt && inh_mode(belt) <= 2) return MT_MODE_FN;
            uint32_t (*view_get_wgt)(uint32_t, uint32_t) = (void *)MT_VIEW_GET_WGT;
            uint32_t (*check_btn)(uint32_t) = (void *)MT_CHECK_FN_BTN;
            for (unsigned i = 0; i < 12u; i++) {
                if (!fn_slot_enabled(fn_view, i)) continue;
                uint32_t w = view_get_wgt(fn_view, fn_btn_ids[i]);
                if (w && check_btn(w) && inh_mode(w) <= 2) {
                    return MT_MODE_FN;
                }
            }
        }
    }

#endif
    if (mt_find_belt(0, 0)) return MT_MODE_BELT;
    if (front) return front;
    if (mt_hm_get_active(0, 0, 0, 0, 0)) return MT_MODE_HM;
#ifdef ZV1_NATIVE
    /* ViewFtpFunction can remain in front while its category layout is
     * unavailable. Allow MENU to leave it, never guess a server row. */
    if (ftp_view()) return MT_MODE_BACK_ONLY;
#endif
    return find_setting_menu_view(0) ? MT_MODE_BACK_ONLY : MT_MODE_NONE;
}

static void handle_belt_release(volatile struct mt_full_state *s, int16_t x, int16_t y,
                                int dx, int dy, uint32_t dur_ms, uint32_t now_ms) {
    if (s->enabled < 2u) return;
    uint32_t grid = 0u, kind = 0u;
    uint32_t belt = mt_find_belt(&grid, &kind);
    if (!belt || !grid) return;

    int ady = iabs(dy), adx = iabs(dx);
    int v_thresh = (dur_ms > 220u) ? 38 : 34;
    if (ady >= v_thresh && ady > adx) {
        int steps = (ady >= 220) ? 3 : ((ady >= 145) ? 2 : 1);
        uint32_t ev = (dy < 0) ? MT_KEY_DOWN : MT_KEY_UP;
        for (int k = 0; k < steps; k++) {
            push_async_event(ev, 4u);
        }
        arm_cooldown(s, now_ms, MT_COOLDOWN_MOVE);
        return;
    }

    if (adx >= v_thresh && adx > ady) {
        uint32_t ev = (dx < 0) ? MT_KEY_RIGHT : MT_KEY_LEFT;
        push_async_event(ev, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_MOVE);
        return;
    }

    if (s->drag_max_delta <= 17u && adx <= 17 && ady <= 17) {
        int (*is_hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
        uint32_t (*get_item)(uint32_t, int) = (void *)MT_GRID_GET_ITEM;
        int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
        struct mt_point pt = {(float)x, (float)y};

        int32_t sel = (int32_t)rd32(grid, 0x340u);
        int32_t c_start = (int32_t)rd32(grid, 0x344u);
        int32_t c_end = (int32_t)rd32(grid, 0x348u);
        float gap = rd_f32(grid, 0x328u);
        if (gap < 20.0f || gap > 140.0f) gap = 64.0f;

        float by = rd_f32(grid, 0x94u);
        float bh = rd_f32(grid, 0x9cu);
        int has_band = (bh >= gap && bh <= 480.0f && by >= -16.0f && by <= 480.0f);

        int best_idx = 0, found = 0;
        int inside = is_hit(grid, &pt) || is_hit(belt, &pt);
        float best_dist = 1.0e9f;
        for (int32_t idx = c_start; idx < c_end; idx++) {
            uint32_t item = get_item(grid, idx);
            if (!item || inh_mode(item) > 2) continue;
            float iy = rd_f32(item, 0x94u), ih = rd_f32(item, 0x9cu);
            if (is_hit(item, &pt)) {
                best_idx = idx;
                found = 1;
                break;
            }
            if (!inside || ih < 12.0f || ih > 140.0f || iy < -16.0f || iy > 480.0f) continue;
            float cy = iy + ih * 0.5f;
            if (has_band && (cy < by - 4.0f || cy > by + bh + 4.0f)) continue;
            float dy_c = fabs_f((float)y - cy);
            if (dy_c <= gap * 0.5f) {
                if (!found || dy_c + 1.5f < best_dist || (idx == sel && dy_c <= best_dist + 1.5f)) {
                    best_dist = dy_c;
                    best_idx = idx;
                    found = 1;
                }
            }
        }
        if (found) {
            int delta = best_idx - sel;
            if (delta == 0) {
                push_async_event(MT_KEY_ENTER, 4u);
                arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
            } else {
                int steps = iabs(delta);
                if (steps > 6) return;
                uint32_t ev = (delta > 0) ? MT_KEY_DOWN : MT_KEY_UP;
                for (int k = 0; k < steps; k++) push_async_event(ev, 4u);
                arm_cooldown(s, now_ms, MT_COOLDOWN_MOVE);
            }
            return;
        }
        if (!inside) mt_hm_tap(x, y, dx, dy, now_ms, s);
    }
}

static void handle_fn_release(volatile struct mt_full_state *s, int16_t x, int16_t y,
                              int dx, int dy, uint32_t dur_ms, uint32_t now_ms) {
    if (s->enabled < 2u) return;
#ifndef ZV1_NATIVE
    int (*fn_exists)(void) = (void *)MT_FN_EXISTS;
    if (!fn_exists()) return;
#endif
    uint32_t belt = 0u;
    uint32_t fn_view = find_fn_menu_view(&belt);
    if (!fn_view) return;

    uint32_t cur_slot = rd32(fn_view, 0x17cu);
    if (cur_slot >= 12u) return;

    int (*is_hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
    uint32_t (*view_get_wgt)(uint32_t, uint32_t) = (void *)MT_VIEW_GET_WGT;
    uint32_t (*check_btn)(uint32_t) = (void *)MT_CHECK_FN_BTN;
    int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
    struct mt_point pt = {(float)x, (float)y};

    int (*belt_hit)(uint32_t, const struct mt_point *) = is_hit;
    if (belt && belt_hit(belt, &pt) && inh_mode(belt) <= 2) {
        int adx = iabs(dx), ady = iabs(dy);
        int thresh = (dur_ms > 220u) ? 28 : 24;
        if (adx >= thresh && adx > ady) {
            int steps = (adx >= 168) ? 3 : ((adx >= 112) ? 2 : 1);
            uint32_t ev = (dx < 0) ? MT_KEY_WHEEL_CW : MT_KEY_WHEEL_CCW;
            for (int k = 0; k < steps; k++) push_async_event(ev, 4u);
            arm_cooldown(s, now_ms, MT_COOLDOWN_MOVE);
            return;
        }
    }

    if (s->drag_max_delta > 17u || iabs(dx) > 17 || iabs(dy) > 17) {
        return;
    }

    int hit_slot = -1;
    float best_d2 = 1.0e9f;
    for (unsigned i = 0; i < 12u; i++) {
        if (!fn_slot_enabled(fn_view, i)) continue;
        uint32_t w = view_get_wgt(fn_view, fn_btn_ids[i]);
        if (!w || !check_btn(w) || inh_mode(w) > 2) continue;
        if (is_hit(w, &pt)) {
            hit_slot = (int)i;
            break;
        }
        {
            float fx = (float)x, fy = (float)y;
            float wx = rd_f32(w, 0x90u), wy = rd_f32(w, 0x94u);
            float ww = rd_f32(w, 0x98u), wh = rd_f32(w, 0x9cu);
            if (ww < 30.0f || ww > 140.0f || wh < 30.0f || wh > 120.0f) continue;
            if (wx < -8.0f || wx > 640.0f || wy < 0.0f || wy > 480.0f) continue;
            if (fx >= wx - 5.0f && fx <= wx + ww + 5.0f &&
                fy >= wy - 5.0f && fy <= wy + wh + 5.0f) {
                float cx = wx + ww * 0.5f, cy = wy + wh * 0.5f;
                float d2 = (fx - cx) * (fx - cx) + (fy - cy) * (fy - cy);
                if (hit_slot < 0 || d2 < best_d2) {
                    best_d2 = d2;
                    hit_slot = (int)i;
                }
            }
        }
    }

    if (hit_slot >= 0) {
        unsigned i = (unsigned)hit_slot;
        if (i == cur_slot) {
            push_async_event(MT_KEY_ENTER, 4u);
            arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
            return;
        }
        (void)fn_bfs_push(fn_view, cur_slot, i);
        arm_cooldown(s, now_ms, MT_COOLDOWN_SHORT);
        return;
    }

    if (belt && inh_mode(belt) <= 2 && is_hit(belt, &pt)) {
        if (x < 235) {
            push_async_event(MT_KEY_WHEEL_CCW, 4u);
        } else if (x > 405) {
            push_async_event(MT_KEY_WHEEL_CW, 4u);
        } else {
            push_async_event(MT_KEY_ENTER, 4u);
            arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
        }
        return;
    }

    if (y <= 139) {
        push_async_event(MT_KEY_MENU, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
    }
}

static void handle_category_release(volatile struct mt_full_state *s, uint32_t menu,
                                    int16_t x, int16_t y, int dx, int dy, uint32_t now_ms) {
    if (iabs(dy) >= 34 || iabs(dx) >= 34) {
        uint32_t key = iabs(dy) > iabs(dx) ? (dy < 0 ? MT_KEY_DOWN : MT_KEY_UP)
                                          : (dx < 0 ? MT_KEY_RIGHT : MT_KEY_LEFT);
        push_async_event(key, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_MOVE);
        return;
    }
    if (s->drag_max_delta > 17u || iabs(dx) > 17 || iabs(dy) > 17) return;
    /* vu2:84e808 binds root -> page -> row. Page is 1-based, row is 0-based. */
    uint32_t root = rd32(menu, 0x12a08u), page = 0u, rows = 0u;
    unsigned p = rd32(menu, 0x1e8u), current = rd32(menu, 0x1ecu);
    int (*child)(uint32_t, unsigned, uint32_t *) = (void *)MT_NODE_IDX_CHILD;
    int (*select)(uint32_t, unsigned) = (void *)MT_NODE_SET_SEL_IDX;
    int (*hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
    int (*init)(uint32_t, uint32_t) = (void *)MT_CAT_INIT;
    struct mt_point pt = {(float)x, (float)y};
    if (!root || rd32(root, 0u) != MT_VT_SETTING_NODE || !p || p > rd32(menu, 0x1e0u) ||
        child(root, p, &page) != 1 || !page || !rd32(page, 0u) ||
        /* Network pages subclass CmnViewSettingNode; verify the methods we use. */
        rd32(rd32(page, 0u), 0x30u) != MT_NODE_SEL_INDEX ||
        rd32(rd32(page, 0u), 0xc0u) != MT_NODE_SET_SEL_IDX ||
        !node_get_child_count(page, &rows) || rows > 7u || current >= rows ||
        rows != rd32(menu, 0x1e4u)) return;
    for (unsigned r = 0; r < rows; ++r) {
        if (!hit(menu + 0x3160u + r * 0x1118u, &pt)) continue;
        if (r != current && (select(page, r + 1u) != 1 || !init(menu, root) ||
                             rd32(menu, 0x1ecu) != r)) return;
        push_async_event(MT_KEY_ENTER, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
        return;
    }
}

static void handle_popup_release(volatile struct mt_full_state *s, uint32_t menu, int category,
                                 int16_t x, int16_t y, int dx, int dy, uint32_t dur_ms, uint32_t now_ms) {
    if (s->enabled < 2u) return;
    uint32_t popup = menu + (category ? 0xbe60u : 0xfb20u);
    unsigned selected = category ? 0x1f0u : 0x1fcu;
    uint32_t ftp = category ? ftp_view() : 0;
    uint32_t view = ftp ? ftp : find_setting_menu_view(menu);
    unsigned view_selected = ftp ? 0x158u : 0x16cu;
    if (ftp && rd32(ftp, 0x164u) != rd32(menu, 0x12a08u)) return;
    if (!view || (!category && !view_has_setting_node(view))) return;

    int (*popup_get_count)(uint32_t) = (void *)MT_POPUP_GET_COUNT;
    int total_i = popup_get_count(popup);
    unsigned total = (total_i > 0) ? (unsigned)total_i : 0u;
    unsigned vis_cnt = rd8(popup, 0x6480u);
    if (total < 1u || total > 128u || vis_cnt < 1u || vis_cnt > MT_MAX_ROWS) {
        return;
    }

    int ady = iabs(dy), adx = iabs(dx);
    int v_thresh = (dur_ms > 220u) ? 26 : 24;
    if (ady >= v_thresh && ady > adx) {
        uint32_t dir = (dy < 0) ? 1u : 0u;
        int steps = (ady >= 156) ? 3 : ((ady >= 104) ? 2 : 1);
        void (*popup_up)(uint32_t) = (void *)(category ? MT_CAT_UP : MT_POPUP_UP);
        void (*popup_down)(uint32_t) = (void *)(category ? MT_CAT_DOWN : MT_POPUP_DOWN);
        for (int k = 0; k < steps; k++) {
            if (dir) popup_down(menu);
            else popup_up(menu);
        }
        *(volatile uint32_t *)(view + view_selected) = rd32(menu, selected);
        return;
    }

    if (s->drag_max_delta > 17u || adx > 17 || ady > 17) {
        return;
    }

    int (*is_hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
    struct mt_point pt = {(float)x, (float)y};
    unsigned top = rd8(popup, 0x648cu);

    int hit_row = -1;
    if (top + 1u <= total) {
        for (unsigned r = 0; r < vis_cnt && top + r + 1u <= total; r++) {
            if (is_hit(popup + 0x1070u + r * 0x398u, &pt) ||
                is_hit(popup + 0x36a8u + r * 0x220u, &pt)) {
                hit_row = (int)r;
                break;
            }
        }
        if (hit_row < 0 && x >= 74 && x <= 566 && y >= 92 && y < 386) {
            unsigned r = udiv_small((unsigned)(y - 92), 48u);
            if (r < vis_cnt && top + r + 1u <= total) {
                hit_row = (int)r;
            }
        }
    }

    if (hit_row >= 0) {
        unsigned r = (unsigned)hit_row;
        unsigned tgt_item = top + r;
        void (*set_popup_row)(uint32_t, uint32_t) = (void *)MT_POPUP_SET_ROW;
        set_popup_row(popup, r);
        *(volatile uint32_t *)(menu + selected) = tgt_item;
        *(volatile uint32_t *)(view + view_selected) = tgt_item;
        if (now_ms) {
            uint32_t u = now_ms + 450u;
            s->popup_cooldown_until_ms = u ? u : 1u;
        }
        push_async_event(MT_KEY_ENTER, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
        return;
    }

    int outside_box = (x < 68 || x > 572 || y < 26 || y > 454);
    if (outside_box ||
        (!is_hit(popup + 0x64cu, &pt) && !is_hit(popup + 0x510u, &pt) &&
         !is_hit(popup + 0x60d8u, &pt) && !is_hit(popup + 0x5c04u, &pt) &&
         !is_hit(popup + 0x2780u, &pt))) {
        push_async_event(MT_KEY_MENU, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
    }
}

static void handle_main_release(volatile struct mt_full_state *s, uint32_t menu,
                                int16_t x, int16_t y, int dx, int dy, uint32_t dur_ms, uint32_t now_ms) {
    if (s->enabled < 2u) return;
    uint32_t root = rd32(menu, 0x186acu);
    if (!root || rd32(root, 0u) != MT_VT_SETTING_NODE) return;

    int (*selected_index)(uint32_t, unsigned *) = (void *)MT_NODE_SEL_INDEX;
    int (*indexed_child)(uint32_t, unsigned, uint32_t *) = (void *)MT_NODE_IDX_CHILD;
    int (*set_selected_index)(uint32_t, unsigned) = (void *)MT_NODE_SET_SEL_IDX;
    int (*is_hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
    int (*enter_selected)(uint32_t, uint32_t) = (void *)MT_MENU_ENTER_SEL;

    uint32_t tabs_cnt = 0u;
    unsigned tab_sel = 0u;
    if (!node_get_child_count(root, &tabs_cnt) || tabs_cnt < 1u || tabs_cnt > MT_MAX_TABS ||
        selected_index(root, &tab_sel) != 1 || tab_sel < 1u || tab_sel > tabs_cnt) {
        return;
    }

    int adx = iabs(dx), ady = iabs(dy);
    int h_thresh = (dur_ms > 220u) ? 36 : 24;
    int is_swipe = (adx >= h_thresh && adx > ady);
    int small_move = (!is_swipe && s->drag_max_delta <= 17u && adx <= 17 && ady <= 17);
    struct mt_point pt = {(float)x, (float)y};

    uint32_t view = find_setting_menu_view(menu);
    if (view) {
        uint32_t pcd = s->popup_cooldown_until_ms;
        if (pcd) {
            if (rd8(view, 0x194u) && now_ms && (int32_t)(now_ms - pcd) < 0) {
                return;
            }
            s->popup_cooldown_until_ms = 0u;
        }
    }

    if (!is_swipe && small_move) {
        int hit_tab = -1;
        for (unsigned i = 0; i < tabs_cnt; i++) {
            if (is_hit(menu + 0x0b9cu + i * 0x220u, &pt)) {
                hit_tab = (int)i;
                break;
            }
        }
        if (hit_tab < 0 && y >= 0 && y < 74 && x >= 10 && x < 630) {
            unsigned col = udiv_small((unsigned)(x - 10) * tabs_cnt, 620u);
            if (col >= tabs_cnt) col = tabs_cnt - 1u;
            hit_tab = (int)col;
        }
        if (hit_tab >= 0) {
            unsigned tgt = (unsigned)hit_tab + 1u;
            if (tgt != tab_sel || rd8(menu, 0x1d8u)) {
                *(volatile uint8_t *)(menu + 0x1d8u) = 0u;
                if (tgt == tab_sel || set_selected_index(root, tgt) == 1) {
                    sync_refresh_view(menu, 1, tgt != tab_sel);
                } else {
                    s->last_err = 1u;
                }
            }
            return;
        }
    }

    uint32_t tab_node = 0u, pages = 0u;
    unsigned page_sel = 0u;
    if (indexed_child(root, tab_sel, &tab_node) != 1 || !tab_node ||
        !node_get_child_count(tab_node, &pages) || pages < 1u || pages > MT_MAX_PAGES ||
        selected_index(tab_node, &page_sel) != 1 || page_sel < 1u || page_sel > pages) {
        return;
    }
    uint32_t page_node = 0u, rows = 0u;
    unsigned row_sel = 0u;
    if (indexed_child(tab_node, page_sel, &page_node) != 1 || !page_node ||
        !node_get_child_count(page_node, &rows) || rows < 1u || rows > MT_MAX_ROWS ||
        selected_index(page_node, &row_sel) != 1 || row_sel < 1u || row_sel > rows) {
        return;
    }

    if (is_swipe) {
        *(volatile uint8_t *)(menu + 0x1d8u) = 0u;
        int wrapped_tab = 0;
        if (dx < 0) {
            if (page_sel < pages) {
                set_selected_index(tab_node, page_sel + 1u);
            } else {
                set_selected_index(root, tab_sel < tabs_cnt ? tab_sel + 1u : 1u);
                wrapped_tab = (tabs_cnt > 1u);
            }
        } else {
            if (page_sel > 1u) {
                set_selected_index(tab_node, page_sel - 1u);
            } else {
                set_selected_index(root, tab_sel > 1u ? tab_sel - 1u : tabs_cnt);
                wrapped_tab = (tabs_cnt > 1u);
            }
        }
        sync_refresh_view(menu, 1, wrapped_tab);
        return;
    }

    if (!small_move) return;

    for (unsigned p = 0; p < pages; p++) {
        if (is_hit(menu + 0x166b4u + p * 0x220u, &pt)) {
            *(volatile uint8_t *)(menu + 0x1d8u) = 0u;
            if (p + 1u != page_sel) {
                if (set_selected_index(tab_node, p + 1u) == 1) {
                    sync_refresh_view(menu, 1, 0);
                } else {
                    s->last_err = 2u;
                }
            }
            return;
        }
    }

    int hit_row = -1;
    unsigned in_tab_focus = rd8(menu, 0x1d8u);
    if (!in_tab_focus && rd32(menu, 0x1f8u) != row_sel - 1u) {
        return;
    }
    for (unsigned r = 0; r < rows; r++) {
        if (is_hit(menu + 0x9350u + r * 0x1118u, &pt)) {
            hit_row = (int)r;
            break;
        }
    }
    if (hit_row < 0 && x >= 12 && x <= 627 && y >= 122 && y < 418) {
        unsigned r = udiv_small((unsigned)(y - 122), 49u);
        if (r < rows) hit_row = (int)r;
    }

    if (hit_row >= 0) {
        unsigned r = (unsigned)hit_row;
        if (in_tab_focus) {
            *(volatile uint8_t *)(menu + 0x1d8u) = 0u;
        }
        if (r + 1u != row_sel || in_tab_focus) {
            if (set_selected_index(page_node, r + 1u) == 1) {
                sync_refresh_view(menu, (int)in_tab_focus, 0);
            } else {
                s->last_err = 3u;
                return;
            }
        }
        if (view) {
            push_async_event(MT_KEY_ENTER, 4u);
        } else {
            uint32_t leaf = 0u;
            if (indexed_child(page_node, r + 1u, &leaf) == 1 && leaf) {
                enter_selected(menu, leaf);
            } else {
                s->last_err = 4u;
            }
        }
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
    }
}

static int separation(uint32_t a, uint32_t b) {
    int x = iabs((int)(a >> 16) - (int)(b >> 16));
    int y = iabs((int)(a & 65535) - (int)(b & 65535));
    unsigned square = (unsigned)(x*x + y*y), root = 0;
    for (unsigned bit = 512; bit; bit >>= 1) {
        unsigned next = root | bit;
        if (next * next <= square) root = next;
    }
    return (int)root;
}

#if defined(ZV1_NATIVE) && !defined(ZV1_WIDGET)
static __attribute__((noinline)) void photo_step(volatile struct mt_full_state *s,
                                                unsigned mode, unsigned now) {
    (void)mode;
    (void)now;
    if (!playback_sink) return;
    unsigned seq = s->sequence;
    __sync_synchronize();
    unsigned id = s->multi, active = s->active;
    unsigned a = s->contact[0], b = s->contact[1];
    unsigned p = s->first[0], q = s->first[1];
    __sync_synchronize();
    if (!id || (seq & 1) || seq != s->sequence) return;
    if (s->gesture_id != id) {
        s->gesture_id = id;
        s->cx = (p >> 16) + (q >> 16);
        s->cy = (p & 65535) + (q & 65535);
        s->span = separation(p, q);
        s->last_step = s->span;
        s->opening = 0;
    }
    if (s->span < 4 || s->opening == END) return;
    unsigned distance = separation(a,b);
    struct pinch_frame frame = {BEGIN, s->cx, s->cy, s->span, s->span};
    if (!s->opening && iabs((int)distance - s->span) >= 4) {
        s->opening = BEGIN;
        playback_sink(&frame);
    }
    if (s->opening && distance >= 4 && distance != s->last_step) {
        frame.phase = UPDATE;
        frame.span = s->last_step = distance;
        playback_sink(&frame);
    }
    if (active != 3) {
        frame.phase = END;
        frame.span = s->last_step;
        if (s->opening) playback_sink(&frame);
        s->opening = END;
    }
}
#else
/* Both builds use playback zoom steps. Only the legacy SMOD pans by key. */
static __attribute__((noinline)) void photo_step(volatile struct mt_full_state *s,
                                                unsigned mode, unsigned now) {
    unsigned seq = s->sequence;
    __sync_synchronize();
    unsigned id = s->multi, a = s->contact[0], b = s->contact[1];
    unsigned p = s->first[0], q = s->first[1];
    __sync_synchronize();
    if (!id || (seq & 1) || seq != s->sequence ||
        (mode != MT_MODE_SINGLE && mode != MT_MODE_ZOOM)) return;
    if (id != s->gesture_id) {
        s->gesture_id = id;
        s->span = separation(p,q);
#ifndef ZV1_NATIVE
        s->cx = (p >> 16) + (q >> 16);
        s->cy = (p & 65535) + (q & 65535);
#endif
        s->last_step = s->opening = 0;
    }
#ifdef ZV1_NATIVE
    if (s->span < 4 || (s->last_step && now - s->last_step < 65)) return;
#else
    if (s->span < 4 || (s->last_step && now - s->last_step < 90)) return;
    int cx = (a >> 16) + (b >> 16), cy = (a & 65535) + (b & 65535);
#endif
    int span = separation(a,b), delta = span - s->span;
    uint32_t key;
    if (mode == MT_MODE_SINGLE && (s->opening || delta < 30)) return;
    if (iabs(delta) >= 26) {
        key = delta > 0 ? MT_KEY_TELE : MT_KEY_WIDE;
        s->span = span;
        s->opening = 1;
#ifndef ZV1_NATIVE
    } else if (mode == MT_MODE_ZOOM) {
        int dx = cx - s->cx, dy = cy - s->cy;
        if (iabs(dx) < 64 && iabs(dy) < 64) return;
        if (iabs(dx) > iabs(dy)) key = dx > 0 ? MT_KEY_LEFT : MT_KEY_RIGHT;
        else key = dy > 0 ? MT_KEY_UP : MT_KEY_DOWN;
#endif
    } else return;
#ifndef ZV1_NATIVE
    s->cx = cx;
    s->cy = cy;
#endif
    s->last_step = now;
    push_async_event(key, 4);
    push_async_event(key - 1, 4);
}
#endif

uint32_t mt_full_press(void *system, void *message) {
    volatile struct mt_full_state *s = MT_STATE;
    if (s->magic != MT_FULL_MAGIC || s->version != MT_FULL_VERSION) {
        return mt_original_press(system, message);
    }
    __sync_fetch_and_add(&s->inflight, 1u);
    uint32_t result = mt_original_press(system, message);
    if (s->enabled && system && message && (uint32_t)system == primary_widget_system()) {
        unsigned mouse = ((const uint8_t *)message)[0x14];
        if (mouse < 4u) {
            s->press_valid = 0u;
            int16_t px = 0, py = 0;
            void (*get_pos)(uint32_t, unsigned, int16_t *, int16_t *) = (void *)MT_GET_POS;
            get_pos((uint32_t)system, mouse, &px, &py);
            if (px != 32767 && py != 32767) {
                s->press_x = px;
                s->press_y = py;
                s->drag_last_x = px;
                s->drag_last_y = py;
                s->drag_max_delta = 0u;
                s->drag_fired = 0u;
                s->press_time_ms = get_mono_ms();
                s->press_mode = detect_touch_mode(0);
                s->press_valid = 1u;
            }
        }
    }
    __sync_fetch_and_sub(&s->inflight, 1u);
    return result;
}

uint32_t mt_full_move(void *system, void *message) {
    volatile struct mt_full_state *s = MT_STATE;
    if (s->magic != MT_FULL_MAGIC || s->version != MT_FULL_VERSION) {
        return mt_original_move(system, message);
    }
    __sync_fetch_and_add(&s->inflight, 1u);
#ifdef ZV1_WIDGET
    if (s->enabled == 2 && s->press_valid && s->multi &&
        (s->press_mode == MT_MODE_SINGLE || s->press_mode == MT_MODE_ZOOM) &&
        system && message && (uint32_t)system == primary_widget_system()) {
        unsigned mode = detect_touch_mode(0);
        if (mode == MT_MODE_SINGLE || mode == MT_MODE_ZOOM) {
            photo_step(s, mode, get_mono_ms());
            __sync_fetch_and_sub(&s->inflight, 1u);
            return 0;
        }
    }
#elif defined(ZV1_NATIVE)
    /* A pinch must not simultaneously feed the single-finger drag path. */
    if (playback_sink && s->enabled == 2 && s->press_valid && s->multi &&
        (s->press_mode == MT_MODE_SINGLE || s->press_mode == MT_MODE_ZOOM) &&
        system && message && (uint32_t)system == primary_widget_system()) {
        unsigned mode = foreground_mode();
        if (mode == MT_MODE_SINGLE || mode == MT_MODE_ZOOM) {
            photo_step(s, mode, 0);
            __sync_fetch_and_sub(&s->inflight, 1u);
            return 0;
        }
    }
#endif
    uint32_t result = mt_original_move(system, message);
    if (s->enabled < 2u || !s->press_valid || !system || !message ||
        (uint32_t)system != primary_widget_system()) {
        goto done;
    }
    unsigned mouse = ((const uint8_t *)message)[0x14];
    if (mouse >= 4u) {
        goto done;
    }
    int16_t x = 0, y = 0;
    void (*get_pos)(uint32_t, unsigned, int16_t *, int16_t *) = (void *)MT_GET_POS;
    get_pos((uint32_t)system, mouse, &x, &y);
    if (x == 32767 || y == 32767) {
        goto done;
    }

    uint32_t adx_p = (uint32_t)iabs((int)x - s->press_x);
    uint32_t ady_p = (uint32_t)iabs((int)y - s->press_y);
    uint32_t max_d = (adx_p > ady_p) ? adx_p : ady_p;
    if (max_d > s->drag_max_delta) {
        s->drag_max_delta = max_d;
    }

    uint32_t pmode = s->press_mode;
    if (s->multi) {
#ifndef ZV1_WIDGET
        if (pmode == MT_MODE_SINGLE || pmode == MT_MODE_ZOOM) {
            unsigned mode = foreground_mode();
            if (mode == MT_MODE_SINGLE || mode == MT_MODE_ZOOM)
                photo_step(s, mode, get_mono_ms());
        }
#endif
        goto done;
    }
    if (pmode != MT_MODE_POPUP && pmode != MT_MODE_BELT && pmode != MT_MODE_FN) {
        goto done;
    }
    if (pmode == MT_MODE_FN) {
        if (iabs((int)x - s->drag_last_x) < 32) goto done;
    } else if (iabs((int)y - s->drag_last_y) < (pmode == MT_MODE_POPUP ? 28 : 52)) {
        goto done;
    }
    uint32_t now_ms = get_mono_ms();
    if (in_cooldown(s, now_ms)) {
        goto done;
    }

    uint32_t menu = 0u;
    uint32_t cur_mode = detect_touch_mode(&menu);
    if (!cur_mode || cur_mode != pmode) {
        goto done;
    }

    if (cur_mode == MT_MODE_POPUP) {
        int dy = (int)y - s->drag_last_y;
        int dx = (int)x - s->drag_last_x;
        int ady = iabs(dy);
        if (ady >= 28 && (s->drag_fired || ady > iabs(dx))) {
            uint32_t view = find_setting_menu_view(menu);
            if (view && rd32(view, 0x1b0u)) {
                int steps = (int)udiv_small((unsigned)ady, 28u);
                if (steps > 3) steps = 3;
                void (*popup_up)(uint32_t) = (void *)MT_POPUP_UP;
                void (*popup_down)(uint32_t) = (void *)MT_POPUP_DOWN;
                for (int k = 0; k < steps; k++) {
                    if (dy < 0) popup_down(menu);
                    else popup_up(menu);
                }
                *(volatile uint32_t *)(view + 0x16cu) = rd32(menu, 0x1fcu);
                int consumed = 28 * steps;
                s->drag_last_y += (dy < 0) ? -consumed : consumed;
                s->drag_fired = 1u;
            }
        }
    } else if (cur_mode == MT_MODE_BELT) {
        int dy = (int)y - s->drag_last_y;
        int dx = (int)x - s->drag_last_x;
        int ady = iabs(dy);
        if (ady >= 52 && (s->drag_fired || ady > iabs(dx))) {
            int steps = (int)udiv_small((unsigned)ady, 52u);
            if (steps > 2) steps = 2;
            uint32_t ev = (dy < 0) ? MT_KEY_DOWN : MT_KEY_UP;
            for (int k = 0; k < steps; k++) push_async_event(ev, 4u);
            int consumed = 52 * steps;
            s->drag_last_y += (dy < 0) ? -consumed : consumed;
            s->drag_fired = 1u;
        }
    } else if (cur_mode == MT_MODE_FN) {
        uint32_t belt = 0u;
        uint32_t fn_view = find_fn_menu_view(&belt);
        if (fn_view && belt) {
            int (*inh_mode)(uint32_t) = (void *)MT_WGT_INH_MODE;
            if (inh_mode(belt) <= 2) {
                int (*is_hit)(uint32_t, const struct mt_point *) = (void *)MT_WGT_IS_HIT;
                struct mt_point p_cur = {(float)x, (float)y};
                struct mt_point p_last = {(float)s->drag_last_x, (float)s->drag_last_y};
                if (is_hit(belt, &p_cur) || is_hit(belt, &p_last)) {
                    int dx = (int)x - s->drag_last_x;
                    int dy = (int)y - s->drag_last_y;
                    int adx = iabs(dx);
                    if (adx >= 32 && (s->drag_fired || adx > iabs(dy))) {
                        int steps = (adx - 32) / 32 + 1;
                        if (steps > 3) steps = 3;
                        uint32_t ev = (dx < 0) ? MT_KEY_WHEEL_CW : MT_KEY_WHEEL_CCW;
                        for (int k = 0; k < steps; k++) push_async_event(ev, 4u);
                        int consumed = 32 * steps;
                        s->drag_last_x += (dx < 0) ? -consumed : consumed;
                        s->drag_fired = 1u;
                    }
                }
            }
        }
    }

done:
    __sync_fetch_and_sub(&s->inflight, 1u);
    return result;
}

uint32_t mt_full_release(void *system, void *message) {
    volatile struct mt_full_state *s = MT_STATE;
    if (s->magic != MT_FULL_MAGIC || s->version != MT_FULL_VERSION) {
        return mt_original_release(system, message);
    }
    __sync_fetch_and_add(&s->inflight, 1u);
    const int track = s->enabled && system && message && (uint32_t)system == primary_widget_system();
    const unsigned mouse = track ? ((const uint8_t *)message)[0x14] : 4u;
    int16_t x = 32767, y = 32767;
    void (*get_pos)(uint32_t, unsigned, int16_t *, int16_t *) = (void *)MT_GET_POS;
    /* Native release can clear the framebuffer position for this contact. */
    if (mouse < 4u) get_pos((uint32_t)system, mouse, &x, &y);
    uint32_t result = mt_original_release(system, message);
    if (!s->enabled || !track) {
        goto done;
    }
    if (mouse >= 4u) {
        s->last_err = 99u;
        goto done;
    }
    int16_t end_x = 32767, end_y = 32767;
    get_pos((uint32_t)system, mouse, &end_x, &end_y);
    if (end_x != 32767 && end_y != 32767) {
        x = end_x;
        y = end_y;
    }

    int has_press = (s->press_valid != 0u);
    uint32_t press_mode = s->press_mode;
    uint32_t press_time = s->press_time_ms;
    int32_t px = s->press_x;
    int32_t py = s->press_y;
    uint32_t drag_fired = s->drag_fired;

    s->press_valid = 0u;
    s->press_mode = MT_MODE_NONE;
    s->press_time_ms = 0u;
    s->drag_fired = 0u;

    if (x == 32767 || y == 32767 || drag_fired) {
        goto done;
    }

    uint32_t now_ms = get_mono_ms();
    if (in_cooldown(s, now_ms)) {
        goto done;
    }

    uint32_t menu = 0u;
    uint32_t cur_mode = detect_touch_mode(&menu);
    if (cur_mode == MT_MODE_NONE) {
        goto done;
    }
    if (s->multi) {
        if (has_press && (press_mode == MT_MODE_SINGLE || press_mode == MT_MODE_ZOOM) &&
            (cur_mode == MT_MODE_SINGLE || cur_mode == MT_MODE_ZOOM))
            photo_step(s, cur_mode, now_ms);
        goto done;
    }
    if (cur_mode == MT_MODE_SINGLE || cur_mode == MT_MODE_ZOOM) goto done;
    /* A release may be the only sample with valid framebuffer coordinates. */
    if (has_press && press_mode != MT_MODE_NONE && press_mode != cur_mode) {
        goto done;
    }
    if (!has_press) s->drag_max_delta = 0u;

    uint32_t dur_ms = (now_ms && press_time && now_ms >= press_time) ? (now_ms - press_time) : 999u;
    int dx = has_press ? (int)x - px : 0;
    int dy = has_press ? (int)y - py : 0;

    if (s->enabled < 2u) {
        goto done;
    }

    int popup = cur_mode == MT_MODE_POPUP || cur_mode == MT_MODE_CAT_POPUP;
    int tap = s->drag_max_delta <= 17u && iabs(dx) <= 17 && iabs(dy) <= 17;
    int footer = x >= 0 && x < 640 && y >= 426 && y < 480;
    int back = (footer && x >= 546) ||
               (popup && x >= 496 && x <= 580 && y >= 404 && y <= 462);
    int guide = popup ? (x >= 424 && x < 496 && y >= 410 && y <= 458)
                      : (footer && x >= 476 && x < 546 &&
                         (cur_mode == MT_MODE_MAIN || cur_mode == MT_MODE_CATEGORY));
    /* The native MENU footer remains usable even with a missing/transitioning node. */
#ifdef A7C_WIDGET
    /* Fn has a MENU footer. In the keyboard the same pixels mean Cancel. */
    if (tap && back && keyboard_active() != 1) {
#else
    if (tap && back && cur_mode != MT_MODE_FN && !keyboard_active()) {
#endif
        push_async_event(MT_KEY_MENU, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
    } else if (tap && guide && has_press) {
        push_async_event(MT_KEY_GUIDE, 4u);
        push_async_event(MT_KEY_GUIDE - 1, 4u);
        arm_cooldown(s, now_ms, MT_COOLDOWN_LONG);
    } else if (cur_mode == MT_MODE_HM) {
        mt_hm_tap(x, y, dx, dy, now_ms, s);
    } else if (cur_mode == MT_MODE_FN) {
        handle_fn_release(s, x, y, dx, dy, dur_ms, now_ms);
    } else if (popup) {
        handle_popup_release(s, menu, cur_mode == MT_MODE_CAT_POPUP, x, y, dx, dy, dur_ms, now_ms);
    } else if (cur_mode == MT_MODE_CATEGORY) {
        handle_category_release(s, menu, x, y, dx, dy, now_ms);
    } else if (cur_mode == MT_MODE_MAIN) {
        handle_main_release(s, menu, x, y, dx, dy, dur_ms, now_ms);
    } else if (cur_mode == MT_MODE_BELT) {
        handle_belt_release(s, x, y, dx, dy, dur_ms, now_ms);
    }

done:
    __sync_fetch_and_sub(&s->inflight, 1u);
    return result;
}

void mt_life(int on) {
    volatile struct mt_full_state *s = MT_STATE;
    if (on) {
        s->magic = 0u;
        __sync_synchronize();
        s->version = MT_FULL_VERSION;
#ifndef ZV1_WIDGET
        s->sequence = s->active = s->multi = s->gesture_id = 0;
#endif
        s->press_valid = 0u;
        s->press_mode = MT_MODE_NONE;
        s->press_time_ms = 0u;
        s->drag_max_delta = 0u;
        s->drag_fired = 0u;
        s->cooldown_until_ms = 0u;
        s->popup_cooldown_until_ms = 0u;
        s->enabled = 2u;
        __sync_synchronize();
        s->magic = MT_FULL_MAGIC;
    } else {
        s->enabled = 0u;
        __sync_synchronize();
        s->magic = 0u;
    }
    __sync_synchronize();
}
