#pragma once

#include <ftxui/screen/color.hpp>
namespace Rose::UI::Theme{

    struct Theme{
        
        ftxui::Color foreground;
        ftxui::Color muted;

        ftxui::Color background;
        ftxui::Color panel;
        ftxui::Color border;

        ftxui::Color primary;
        ftxui::Color secondary;
        ftxui::Color accent;
        ftxui::Color selected;
        ftxui::Color disabled;

        ftxui::Color success;
        ftxui::Color warning;
        ftxui::Color error;

        ftxui::Color visualizer;

    };

    inline const Theme ROSE{

        .foreground = ftxui::Color::RGB(233, 223, 234),
        .muted = ftxui::Color::RGB(169, 155, 175),
        .background = ftxui::Color::RGB(23, 20, 29),
        .panel = ftxui::Color::RGB(33, 28, 39),
        .border = ftxui::Color::RGB(69, 55, 71),
        .primary = ftxui::Color::RGB(240, 139, 175),
        .secondary = ftxui::Color::RGB(182, 154, 203),
        .accent = ftxui::Color::RGB(128, 216, 208),
        .selected = ftxui::Color::RGB(107, 61, 89),
        .disabled = ftxui::Color::RGB(102, 91, 107),
        .success = ftxui::Color::RGB(145, 201, 154),
        .warning = ftxui::Color::RGB(232, 194, 125),
        .error = ftxui::Color::RGB(228, 125, 145),
        .visualizer = ftxui::Color::RGB(215, 125, 175)
    };

    inline const Theme SUNFLOWER{

        .foreground = ftxui::Color::RGB(242, 236, 214),
        .muted = ftxui::Color::RGB(178, 166, 132),
        .background = ftxui::Color::RGB(26, 22, 15),
        .panel = ftxui::Color::RGB(38, 32, 22),
        .border = ftxui::Color::RGB(82, 67, 41),
        .primary = ftxui::Color::RGB(245, 196, 66),
        .secondary = ftxui::Color::RGB(214, 140, 56),
        .accent = ftxui::Color::RGB(130, 201, 168),
        .selected = ftxui::Color::RGB(115, 82, 28),
        .disabled = ftxui::Color::RGB(108, 99, 78),
        .success = ftxui::Color::RGB(142, 206, 128),
        .warning = ftxui::Color::RGB(244, 184, 72),
        .error = ftxui::Color::RGB(226, 108, 92),
        .visualizer = ftxui::Color::RGB(238, 162, 58)
    };

    inline const Theme LAVENDER{
        
        .foreground = ftxui::Color::RGB(234, 229, 245),
        .muted = ftxui::Color::RGB(164, 156, 186),
        .background = ftxui::Color::RGB(22, 20, 34),
        .panel = ftxui::Color::RGB(32, 29, 48),
        .border = ftxui::Color::RGB(66, 59, 92),
        .primary = ftxui::Color::RGB(176, 152, 242),
        .secondary = ftxui::Color::RGB(138, 178, 232),
        .accent = ftxui::Color::RGB(146, 212, 184),
        .selected = ftxui::Color::RGB(84, 66, 128),
        .disabled = ftxui::Color::RGB(98, 92, 118),
        .success = ftxui::Color::RGB(142, 210, 168),
        .warning = ftxui::Color::RGB(234, 198, 128),
        .error = ftxui::Color::RGB(228, 122, 156),
        .visualizer = ftxui::Color::RGB(162, 134, 238)
    };

    inline const Theme BLUEBELL{

        .foreground = ftxui::Color::RGB(222, 232, 246),
        .muted = ftxui::Color::RGB(142, 162, 190),
        .background = ftxui::Color::RGB(15, 22, 34),
        .panel = ftxui::Color::RGB(23, 33, 49),
        .border = ftxui::Color::RGB(47, 68, 98),
        .primary = ftxui::Color::RGB(112, 164, 245),
        .secondary = ftxui::Color::RGB(154, 136, 232),
        .accent = ftxui::Color::RGB(122, 216, 214),
        .selected = ftxui::Color::RGB(46, 82, 136),
        .disabled = ftxui::Color::RGB(82, 98, 122),
        .success = ftxui::Color::RGB(132, 206, 164),
        .warning = ftxui::Color::RGB(232, 192, 118),
        .error = ftxui::Color::RGB(228, 118, 138),
        .visualizer = ftxui::Color::RGB(126, 148, 242)
    };

    inline const Theme HIBISCUS{

        .foreground = ftxui::Color::RGB(246, 226, 228),
        .muted = ftxui::Color::RGB(186, 148, 154),
        .background = ftxui::Color::RGB(30, 16, 21),
        .panel = ftxui::Color::RGB(44, 24, 31),
        .border = ftxui::Color::RGB(92, 46, 58),
        .primary = ftxui::Color::RGB(238, 86, 112),
        .secondary = ftxui::Color::RGB(244, 154, 92),
        .accent = ftxui::Color::RGB(94, 212, 198),
        .selected = ftxui::Color::RGB(128, 42, 62),
        .disabled = ftxui::Color::RGB(114, 88, 94),
        .success = ftxui::Color::RGB(136, 208, 156),
        .warning = ftxui::Color::RGB(244, 188, 98),
        .error = ftxui::Color::RGB(242, 94, 94),
        .visualizer = ftxui::Color::RGB(236, 114, 136)
    };

    inline const Theme LOTUS{

        .foreground = ftxui::Color::RGB(240, 232, 236),
        .muted = ftxui::Color::RGB(174, 162, 169),
        .background = ftxui::Color::RGB(20, 26, 27),
        .panel = ftxui::Color::RGB(29, 38, 39),
        .border = ftxui::Color::RGB(60, 79, 78),
        .primary = ftxui::Color::RGB(242, 174, 196),
        .secondary = ftxui::Color::RGB(138, 204, 192),
        .accent = ftxui::Color::RGB(238, 206, 146),
        .selected = ftxui::Color::RGB(98, 76, 88),
        .disabled = ftxui::Color::RGB(102, 108, 108),
        .success = ftxui::Color::RGB(142, 212, 172),
        .warning = ftxui::Color::RGB(236, 198, 128),
        .error = ftxui::Color::RGB(228, 124, 138),
        .visualizer = ftxui::Color::RGB(218, 156, 184)
    };

    inline const Theme MARIGOLD{

        .foreground = ftxui::Color::RGB(245, 232, 216),
        .muted = ftxui::Color::RGB(184, 158, 132),
        .background = ftxui::Color::RGB(31, 19, 13),
        .panel = ftxui::Color::RGB(45, 28, 19),
        .border = ftxui::Color::RGB(96, 58, 36),
        .primary = ftxui::Color::RGB(244, 138, 54),
        .secondary = ftxui::Color::RGB(234, 192, 74),
        .accent = ftxui::Color::RGB(130, 206, 186),
        .selected = ftxui::Color::RGB(128, 68, 28),
        .disabled = ftxui::Color::RGB(116, 94, 78),
        .success = ftxui::Color::RGB(144, 206, 134),
        .warning = ftxui::Color::RGB(246, 182, 68),
        .error = ftxui::Color::RGB(228, 98, 86),
        .visualizer = ftxui::Color::RGB(240, 122, 72)
    };

    inline const Theme IRIS{

        .foreground = ftxui::Color::RGB(232, 226, 246),
        .muted = ftxui::Color::RGB(160, 150, 190),
        .background = ftxui::Color::RGB(20, 16, 34),
        .panel = ftxui::Color::RGB(30, 24, 49),
        .border = ftxui::Color::RGB(66, 52, 98),
        .primary = ftxui::Color::RGB(154, 114, 238),
        .secondary = ftxui::Color::RGB(112, 164, 236),
        .accent = ftxui::Color::RGB(240, 196, 82),
        .selected = ftxui::Color::RGB(84, 56, 136),
        .disabled = ftxui::Color::RGB(96, 90, 120),
        .success = ftxui::Color::RGB(138, 208, 166),
        .warning = ftxui::Color::RGB(238, 192, 98),
        .error = ftxui::Color::RGB(228, 114, 148),
        .visualizer = ftxui::Color::RGB(178, 124, 236)
    };

    inline const Theme CAMELLIA{

        .foreground = ftxui::Color::RGB(238, 228, 230),
        .muted = ftxui::Color::RGB(166, 156, 160),
        .background = ftxui::Color::RGB(17, 26, 22),
        .panel = ftxui::Color::RGB(25, 38, 32),
        .border = ftxui::Color::RGB(52, 78, 65),
        .primary = ftxui::Color::RGB(218, 86, 114),
        .secondary = ftxui::Color::RGB(122, 194, 154),
        .accent = ftxui::Color::RGB(236, 196, 132),
        .selected = ftxui::Color::RGB(108, 46, 60),
        .disabled = ftxui::Color::RGB(94, 106, 100),
        .success = ftxui::Color::RGB(126, 208, 154),
        .warning = ftxui::Color::RGB(234, 188, 110),
        .error = ftxui::Color::RGB(226, 96, 106),
        .visualizer = ftxui::Color::RGB(214, 112, 148)
    };

    inline const Theme HYDRANGEA{

        .foreground = ftxui::Color::RGB(226, 236, 242),
        .muted = ftxui::Color::RGB(152, 172, 184),
        .background = ftxui::Color::RGB(17, 25, 31),
        .panel = ftxui::Color::RGB(25, 37, 45),
        .border = ftxui::Color::RGB(52, 76, 90),
        .primary = ftxui::Color::RGB(132, 188, 238),
        .secondary = ftxui::Color::RGB(182, 162, 234),
        .accent = ftxui::Color::RGB(124, 216, 196),
        .selected = ftxui::Color::RGB(54, 92, 122),
        .disabled = ftxui::Color::RGB(88, 104, 114),
        .success = ftxui::Color::RGB(136, 208, 172),
        .warning = ftxui::Color::RGB(232, 196, 126),
        .error = ftxui::Color::RGB(228, 124, 146),
        .visualizer = ftxui::Color::RGB(144, 198, 228)
    };

    inline const Theme DAHLIA{

        .foreground = ftxui::Color::RGB(242, 226, 232),
        .muted = ftxui::Color::RGB(178, 152, 164),
        .background = ftxui::Color::RGB(26, 15, 22),
        .panel = ftxui::Color::RGB(39, 23, 33),
        .border = ftxui::Color::RGB(84, 48, 68),
        .primary = ftxui::Color::RGB(204, 88, 136),
        .secondary = ftxui::Color::RGB(234, 144, 92),
        .accent = ftxui::Color::RGB(134, 210, 198),
        .selected = ftxui::Color::RGB(112, 46, 78),
        .disabled = ftxui::Color::RGB(108, 88, 98),
        .success = ftxui::Color::RGB(140, 206, 156),
        .warning = ftxui::Color::RGB(238, 188, 104),
        .error = ftxui::Color::RGB(228, 98, 116),
        .visualizer = ftxui::Color::RGB(216, 106, 164)
    };
}