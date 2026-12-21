#include "settings.h"

namespace osu {

using namespace Qt::StringLiterals;

Palette presetPalette(const QString &name)
{
    if (name == u"dark"_s) {
        return {
            {u"accent"_s, u"#FF66AA"_s},
            {u"accent_dark"_s, u"#FF8EC0"_s},
            {u"accent_soft"_s, u"#33222C"_s},
            {u"accent_soft_hover"_s, u"#442D3B"_s},
            {u"bg"_s, u"#141418"_s},
            {u"card"_s, u"#1E1E24"_s},
            {u"input"_s, u"#26262E"_s},
            {u"border"_s, u"#363642"_s},
            {u"text"_s, u"#F0F0F5"_s},
            {u"muted"_s, u"#9A9AA8"_s},
            {u"disabled_bg"_s, u"#2B2B34"_s},
            {u"disabled_fg"_s, u"#6C6C78"_s},
            {u"ok"_s, u"#4ADE80"_s},
            {u"err"_s, u"#F87171"_s},
            {u"log_bg"_s, u"#111115"_s},
            {u"log_fg"_s, u"#E6E6EE"_s},
            {u"slider_track"_s, u"#363642"_s},
            {u"slider_thumb"_s, u"#1E1E24"_s},
        };
    }
    return {
        {u"accent"_s, u"#FF66AA"_s},
        {u"accent_dark"_s, u"#E5508F"_s},
        {u"accent_soft"_s, u"#FFE6F0"_s},
        {u"accent_soft_hover"_s, u"#FFD3E5"_s},
        {u"bg"_s, u"#FFFFFF"_s},
        {u"card"_s, u"#FFFFFF"_s},
        {u"input"_s, u"#FFF8FB"_s},
        {u"border"_s, u"#F2D6E2"_s},
        {u"text"_s, u"#333333"_s},
        {u"muted"_s, u"#8A8A8A"_s},
        {u"disabled_bg"_s, u"#EAEAEA"_s},
        {u"disabled_fg"_s, u"#A0A0A0"_s},
        {u"ok"_s, u"#22C55E"_s},
        {u"err"_s, u"#EF4444"_s},
        {u"log_bg"_s, u"#1E1E1E"_s},
        {u"log_fg"_s, u"#E6E6E6"_s},
        {u"slider_track"_s, u"#F2D6E2"_s},
        {u"slider_thumb"_s, u"#FFFFFF"_s},
    };
}

}
