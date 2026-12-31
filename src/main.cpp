#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/general.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace geode::prelude;

struct Theme {
    const char* name;
    ccColor3B bg, main, accent;
    float height;
    float size;
    float angle;
    float jitter;
    float move;
};

static const Theme THEMES[8] = {
    {"Electro",    {10,10,35},   {0,255,255},   {255,255,0},   210, 1.0f, 45, 60,  30},
    {"Void",       {0,0,0},      {70,0,110},    {180,180,200}, 240, 1.6f, 15, 90,  60},
    {"Valentine",  {90,15,45},   {255,80,140},  {255,200,220}, 200, 0.9f, 45, 30,  20},
    {"Underwater", {0,40,90},    {0,150,180},   {150,255,220}, 180, 0.6f, 0,  90,  40},
    {"Modern",     {40,40,45},   {240,240,240}, {255,120,0},   220, 1.4f, 0,  0,   30},
    {"Sky High",   {90,180,255}, {255,255,255}, {255,230,120}, 270, 1.8f, 0,  50,  20},
    {"Earthly",    {120,190,220},{60,140,50},   {130,90,50},   120, 1.2f, 10, 40,  15},
    {"Hell",       {45,0,0},     {255,60,0},    {255,170,0},   190, 1.1f, 45, 70,  50},
};

struct Piece {
    float x, y, scale, rot;
    bool accent;
    int group;
};

static std::vector<Piece> makePieces(Theme const& t, float length, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> r(-1.f, 1.f);
    std::vector<Piece> out;
    auto steps = static_cast<std::size_t>(std::max(0.f, std::floor(length / 75.f) + 1.f));
    out.reserve(steps * 3);
    int i = 0;
    for (float x = 0; x <= length; x += 75, i++) {
        out.push_back({
            x, t.height + r(rng) * t.jitter,
            t.size * (1 + r(rng) * .3f),
            t.angle, i % 3 == 0, i % 5
        });
        out.push_back({
            x + 35, t.height + 60 + r(rng) * t.jitter,
            t.size * .35f, t.angle + r(rng) * 20,
            true, (i + 2) % 5
        });
        out.push_back({
            x + 20, 15 + (r(rng) + 1) * 10,
            t.size * .8f, t.angle,
            i % 2 == 0, -1
        });
    }
    return out;
}

static void fail(std::string const& why) {
    Notification::create(why, NotificationIcon::Error)->show();
}

static std::vector<Piece> readDesign(std::string const& text) {
    auto a = text.find('{');
    auto b = text.rfind('}');
    if (a == std::string::npos || b == std::string::npos || b < a) return {};

    auto parsed = matjson::parse(text.substr(a, b - a + 1));
    if (parsed.isErr()) return {};
    auto design = parsed.unwrap();
    auto num = [](matjson::Value const& v, char const* key, double lo, double hi) {
        auto value = v[key].asDouble();
        return static_cast<float>(std::clamp(value.unwrapOr(lo), lo, hi));
    };

    std::vector<Piece> segment;
    auto pieces = design["pieces"];
    if (!pieces.isArray()) return {};
    for (auto const& v : pieces) {
        if (segment.size() >= 40) break;
        if (!v.isObject()) continue;
        segment.push_back({
            num(v, "x", 0, 600),
            num(v, "y", 0, 400),
            num(v, "s", .2, 3),
            num(v, "r", 0, 360),
            num(v, "c", 0, 1) > .5f,
            static_cast<int>(num(v, "g", -1, 4))
        });
    }
    return segment;
}

class ThemePopup : public Popup {
protected:
    EditorUI* m_ui = nullptr;
    int m_selected = -1;
    std::vector<CCMenuItemSpriteExtra*> m_choices;
    std::vector<CCLabelBMFont*> m_labels;

    CCNode* makePreview(Theme const& t) {
        auto draw = CCDrawNode::create();
        draw->setContentSize({90, 60});
        auto rect = [&](float x, float y, float half, float deg, ccColor3B c) {
            float a = CC_DEGREES_TO_RADIANS(deg);
            float cs = cosf(a) * half, sn = sinf(a) * half;
            CCPoint v[4] = {
                {x - cs + sn, y - sn - cs},
                {x + cs + sn, y + sn - cs},
                {x + cs - sn, y + sn + cs},
                {x - cs - sn, y - sn + cs}
            };
            draw->drawPolygon(v, 4, ccc4FFromccc3B(c), 0, ccc4FFromccc3B(c));
        };
        rect(45, 30, 30, 0, t.bg);
        CCPoint back[4] = {{0, 0}, {90, 0}, {90, 60}, {0, 60}};
        draw->drawPolygon(back, 4, ccc4FFromccc3B(t.bg), 1, {1, 1, 1, 1});
        for (auto& p : makePieces(t, 280, 1)) {
            float x = 8 + p.x * .23f;
            float y = std::min(52.f, 6 + p.y * .15f);
            if (x < 82) rect(x, y, p.scale * 4, p.rot, p.accent ? t.accent : t.main);
        }
        return draw;
    }

    bool init(EditorUI* ui) {
        if (!Popup::init(430.f, 280.f)) return false;
        m_ui = ui;
        setTitle("Choose a Theme");

        for (int i = 0; i < 8; i++) {
            auto card = CCNode::create();
            card->setContentSize({90, 78});
            auto pic = makePreview(THEMES[i]);
            pic->setPosition({0, 18});
            card->addChild(pic);
            auto label = CCLabelBMFont::create(THEMES[i].name, "bigFont.fnt");
            label->setScale(.35f);
            label->setPosition({45, 8});
            card->addChild(label);
            m_labels.push_back(label);

            auto btn = CCMenuItemSpriteExtra::create(
                card, this, menu_selector(ThemePopup::onPick)
            );
            btn->setTag(i);
            btn->setPosition({65.f + (i % 4) * 100.f, 200.f - (i / 4) * 95.f});
            m_buttonMenu->addChild(btn);
        }

        auto addChoice = [&](char const* text, float x, SEL_MenuHandler callback) {
            auto sprite = ButtonSprite::create(text);
            sprite->setScale(.7f);
            auto btn = CCMenuItemSpriteExtra::create(sprite, this, callback);
            btn->setPosition({x, 28});
            btn->setVisible(false);
            m_buttonMenu->addChild(btn);
            m_choices.push_back(btn);
        };
        addChoice("Built-in", 90, menu_selector(ThemePopup::onBuiltIn));
        addChoice("Copy for AI", 215, menu_selector(ThemePopup::onCopy));
        addChoice("Paste design", 340, menu_selector(ThemePopup::onPaste));
        return true;
    }

    void onPick(CCObject* sender) {
        m_selected = sender->getTag();
        for (int i = 0; i < 8; i++) {
            m_labels[i]->setColor(
                i == m_selected ? ccColor3B{0, 255, 0} : ccColor3B{255, 255, 255}
            );
        }
        for (auto btn : m_choices) {
            if (btn->isVisible()) continue;
            btn->setVisible(true);
            btn->setScale(0.f);
            btn->runAction(CCEaseElasticOut::create(CCScaleTo::create(.5f, 1.f), .6f));
        }
    }

    void onBuiltIn(CCObject*) {
        if (m_selected < 0) return;
        decorate(m_ui, THEMES[m_selected], {});
        onClose(nullptr);
    }

    void onCopy(CCObject*) {
        if (m_selected < 0) return;
        auto prompt = fmt::format(
            "Design decoration for a Geometry Dash level with the theme '{}'. "
            "You can only use squares. Make a 600 unit wide segment that repeats. "
            "Reply with only JSON: {{\"pieces\":[{{\"x\":0-600,\"y\":0-400,"
            "\"s\":0.2-3 (size, 1 = 30 units),\"r\":0-360 (rotation),"
            "\"c\":0 or 1 (main or accent color),\"g\":-1 to 4 (moving group, -1 = still)}}]}}. "
            "Use 25 to 40 pieces and put at least one in each group 0-4. "
            "Layer them to suggest scenery that fits the theme.",
            THEMES[m_selected].name
        );
        utils::clipboard::write(prompt);
        Notification::create(
            "Copied! Paste it into an AI chat",
            NotificationIcon::Success
        )->show();
    }

    void onPaste(CCObject*) {
        if (m_selected < 0) return;
        auto design = readDesign(utils::clipboard::read());
        if (design.empty()) return fail("Copy the AI's whole reply first");
        decorate(m_ui, THEMES[m_selected], design);
        onClose(nullptr);
    }

    static void decorate(EditorUI* ui, Theme const& t, std::vector<Piece> const& design) {
        auto editor = ui->m_editorLayer;

        float length = 1500;
        std::set<int> used;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            length = std::max(length, obj->getPositionX());
            if (obj->m_groups) {
                for (int i = 0; i < obj->m_groupCount; i++) {
                    used.insert((*obj->m_groups)[i]);
                }
            }
        }
        length = std::min(length, 30000.f);

        std::vector<int> groups;
        for (int id = 100; groups.size() < 5 && id < 9999; id++) {
            if (!used.count(id)) groups.push_back(id);
        }
        if (groups.size() < 5) {
            return fail("Could not find enough free group IDs");
        }

        std::string s;
        auto color = [&](int channel, ccColor3B c, float y) {
            s += fmt::format(
                "1,899,2,0,3,{:.1f},7,{},8,{},9,{},10,0,23,{};",
                y, int(c.r), int(c.g), int(c.b), channel
            );
        };
        color(1000, t.bg, 465);
        color(1001, ccColor3B{
            static_cast<GLubyte>(t.bg.r / 2),
            static_cast<GLubyte>(t.bg.g / 2),
            static_cast<GLubyte>(t.bg.b / 2)
        }, 495);
        color(900, t.main, 525);
        color(901, t.accent, 555);

        std::vector<Piece> pieces;
        if (design.empty()) {
            std::random_device rd;
            pieces = makePieces(t, length, rd());
        } else {
            for (float start = 0; start <= length; start += 600) {
                for (auto p : design) {
                    p.x = std::clamp(p.x + start, 0.f, 30000.f);
                    pieces.push_back(p);
                }
            }
        }

        for (auto& p : pieces) {
            s += fmt::format(
                "1,211,2,{:.1f},3,{:.1f},32,{:.2f},6,{:.1f},21,{},24,-3,121,1",
                p.x, p.y, p.scale, p.rot, p.accent ? 901 : 900
            );
            if (p.group >= 0) s += fmt::format(",57,{}", groups[p.group]);
            s += ";";
        }

        for (int g = 0; g < 5; g++) {
            float x = 150 + g * (length - 500) / 5;
            for (int back = 0; back < 2; back++) {
                s += fmt::format(
                    "1,901,2,{:.1f},3,{},28,0,29,{},10,1,30,1,85,2,51,{};",
                    x + back * 330,
                    600 + g * 30,
                    back ? -t.move : t.move,
                    groups[g]
                );
            }
        }

        editor->createObjectsFromString(s, false, false);
        Notification::create(
            fmt::format("{} decoration added!", t.name),
            NotificationIcon::Success
        )->show();
    }

public:
    static ThemePopup* create(EditorUI* ui) {
        auto ret = new ThemePopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;
        if (auto menu = this->getChildByID("settings-menu")) {
            auto sprite = ButtonSprite::create("Deco");
            sprite->setScale(.5f);
            auto btn = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(DecoEditorUI::onDeco)
            );
            btn->setID("deco-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onDeco(CCObject*) {
        if (auto popup = ThemePopup::create(this)) popup->show();
    }
};

