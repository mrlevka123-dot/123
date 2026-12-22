#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cstdlib>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr int kOverlayZOrder = 100000;

    class TransitionOverlay final : public CCLayerColor {
    public:
        static TransitionOverlay* create(ccColor4B color, CCSize size) {
            auto* overlay = new TransitionOverlay();
            if (overlay && overlay->initWithColor(color, size.width, size.height)) {
                overlay->autorelease();
                overlay->setAnchorPoint({0.5f, 0.5f});
                overlay->setPosition({size.width * 0.5f, size.height * 0.5f});
                overlay->setTouchEnabled(false);
                return overlay;
            }
            CC_SAFE_DELETE(overlay);
            return nullptr;
        }

        void removeSelf() {
            this->removeFromParent();
        }

        CCAction* finishAfter(float seconds) {
            return CCSequence::create(
                CCDelayTime::create(seconds),
                CCCallFunc::create(this, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            );
        }
    };

    static std::string getTransitionStyle() {
        auto style = Mod::get()->getSettingValue<std::string>("style");
        if (style == "Random") {
            static constexpr const char* styles[] = {
                "Fade", "Zoom", "Slide", "Spin", "Glitch", "Flash", "Pixelate"
            };
            return styles[std::rand() % 7];
        }
        return style;
    }

    static void playWhoosh() {
        auto volume = static_cast<float>(
            Mod::get()->getSettingValue<double>("whoosh-volume")
        );
        volume = std::clamp(volume, 0.0f, 1.0f);
        if (volume <= 0.0f) return;

        auto path = (Mod::get()->getResourcesDir() / "sounds" / "whoosh.wav").string();
        FMODAudioEngine::sharedEngine()->playEffect(path, 1.0f, 0.0f, volume);
    }

    static void addGlitchStrips(TransitionOverlay* overlay, CCSize size, float duration) {
        constexpr int stripCount = 9;
        for (int i = 0; i < stripCount; ++i) {
            const float stripHeight = 3.0f + static_cast<float>((i * 7) % 8);
            const float y = static_cast<float>((i + 1) * size.height) / (stripCount + 1);
            ccColor4B tint = (i % 3 == 0)
                ? ccColor4B{255, 255, 255, 95}
                : (i % 3 == 1)
                    ? ccColor4B{0, 220, 255, 80}
                    : ccColor4B{255, 0, 160, 80};

            auto* strip = CCLayerColor::create(tint, size.width, stripHeight);
            if (!strip) continue;
            strip->setAnchorPoint({0.0f, 0.0f});
            strip->setPosition({0.0f, y});
            overlay->addChild(strip, 2);

            const float offset = (i % 2 == 0) ? 18.0f : -18.0f;
            strip->runAction(CCSequence::create(
                CCDelayTime::create(duration * 0.08f * static_cast<float>(i % 3)),
                CCSpawn::create(
                    CCMoveBy::create(duration * 0.35f, {offset, 0.0f}),
                    CCFadeOut::create(duration * 0.45f),
                    nullptr
                ),
                nullptr
            ));
        }
    }

    static void runPixelate(TransitionOverlay* overlay, CCSize size, float duration) {
        constexpr int columns = 14;
        constexpr int rows = 8;
        const float tileWidth = size.width / static_cast<float>(columns);
        const float tileHeight = size.height / static_cast<float>(rows);
        const int tileCount = columns * rows;

        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < columns; ++x) {
                auto* tile = CCLayerColor::create(
                    ccColor4B{0, 0, 0, 255}, tileWidth + 1.0f, tileHeight + 1.0f
                );
                if (!tile) continue;

                tile->setAnchorPoint({0.0f, 0.0f});
                tile->setPosition({x * tileWidth, y * tileHeight});
                overlay->addChild(tile, 3);

                const int order = (x * 29 + y * 17 + (x * y * 3)) % tileCount;
                const float delay = (static_cast<float>(order) / tileCount) * duration * 0.42f;
                tile->runAction(CCSequence::create(
                    CCDelayTime::create(delay),
                    CCFadeOut::create(duration * 0.58f),
                    nullptr
                ));
            }
        }
    }

    static void runTransition(PlayLayer* layer) {
        auto* mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled")) return;

        const auto size = CCDirector::sharedDirector()->getWinSize();
        const float duration = std::clamp(
            static_cast<float>(mod->getSettingValue<double>("duration")),
            0.2f,
            2.0f
        );
        const auto style = getTransitionStyle();

        const bool flash = style == "Flash";
        const bool pixelate = style == "Pixelate";
        const ccColor4B overlayColor = pixelate
            ? ccColor4B{0, 0, 0, 0}
            : flash
                ? ccColor4B{255, 255, 255, 255}
                : ccColor4B{0, 0, 0, 255};

        auto* overlay = TransitionOverlay::create(overlayColor, size);
        if (!overlay) return;

        if (style == "Glitch" || style == "Pixelate") {
            overlay->setAnchorPoint({0.0f, 0.0f});
            overlay->setPosition({0.0f, 0.0f});
        }
        layer->addChild(overlay, kOverlayZOrder);

        if (mod->getSettingValue<bool>("whoosh-enabled")) {
            playWhoosh();
        }

        if (style == "Fade" || style == "Flash") {
            overlay->runAction(CCSequence::create(
                CCFadeOut::create(duration),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        } else if (style == "Zoom") {
            overlay->runAction(CCSequence::create(
                CCSpawn::create(
                    CCScaleTo::create(duration, 0.01f),
                    CCFadeOut::create(duration),
                    nullptr
                ),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        } else if (style == "Slide") {
            overlay->runAction(CCSequence::create(
                CCMoveBy::create(duration, {size.width, 0.0f}),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        } else if (style == "Spin") {
            overlay->runAction(CCSequence::create(
                CCSpawn::create(
                    CCScaleTo::create(duration, 0.01f),
                    CCRotateBy::create(duration, 300.0f),
                    CCFadeOut::create(duration),
                    nullptr
                ),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        } else if (style == "Glitch") {
            addGlitchStrips(overlay, size, duration);
            overlay->runAction(CCSequence::create(
                CCFadeTo::create(duration * 0.10f, 95),
                CCFadeTo::create(duration * 0.08f, 255),
                CCFadeTo::create(duration * 0.10f, 125),
                CCFadeTo::create(duration * 0.08f, 255),
                CCFadeOut::create(duration * 0.64f),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        } else if (style == "Pixelate") {
            runPixelate(overlay, size, duration);
            overlay->runAction(overlay->finishAfter(duration));
        } else {
            overlay->runAction(CCSequence::create(
                CCFadeOut::create(duration),
                CCCallFunc::create(overlay, callfunc_selector(TransitionOverlay::removeSelf)),
                nullptr
            ));
        }
    }
}

class $modify(LevelTransitionsPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        runTransition(this);
        return true;
    }
};
