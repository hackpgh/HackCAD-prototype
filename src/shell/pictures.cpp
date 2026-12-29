#include "pictures.h"

#include "interface_scale.h"

#include <QFont>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace {

constexpr QRgb GROUND = 0xf1f3f5, LINE = 0x6b7278, NONE = 0xffffffff;

/** A part of a picture. A picture is all rows with its name, the first one at the back. */
struct Shape {
    const char *picture;
    const char *path; ///< As in SVG, with two letters more: `O` x y radius is a circle, `R` x y width height radius a box.
    QRgb fill, line;
};

// The drawings of the design: design/mockups/shared/, and for the tools design/screens/SCR-SHELL-05/. Types are on a sheet of
// 280 x 110, tools on one of 56 x 40, the types of a hole (design/screens/SCR-MODEL-08/) on one of 36 x 24, those of a joint between
// placed parts (design/screens/DLG-ASM-01/) on one of 44 x 32, the kinds of a board (design/screens/DLG-ELEC-01/) on one of 170 x 84,
// all others on one of 112 x 72.
constexpr Shape SHAPES[] = {
    {"hole-simple", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-simple", "M14 4L22 4L22 21L14 21z", 0xffffff, LINE},
    {"hole-bore", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-bore", "M9 4L27 4L27 10L22 10L22 21L14 21L14 10L9 10z", 0xffffff, LINE},
    {"hole-sink", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-sink", "M9 4L27 4L22 10L22 21L14 21L14 10z", 0xffffff, LINE},
    {"hole-tapped", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-tapped", "M14 4L22 4L22 18L18 21L14 18z", 0xffffff, LINE},
    {"hole-tapped", "M12 7l12 3M12 11l12 3M12 15l12 3", NONE, LINE},
    {"hole-insert", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-insert", "M12 4L24 4L24 19L12 19z", 0xffffff, LINE},
    {"hole-insert", "M12 4h3v12h-3zM21 4h3v12h-3z", 0xc9a24a, LINE},
    {"hole-slot", "M1 4L35 4L35 21L1 21z", 0x9cc3ee, LINE},
    {"hole-slot", "M7 4L29 4L29 21L7 21z", 0xffffff, LINE},
    {"hole-slot", "M11 12.5h14M13 10l-3 2.5 3 2.5M23 10l3 2.5-3 2.5", NONE, 0x1f6fd0},
    {"part-bin", "M22 26h68l-6 34H28z", 0xd7e6f7, LINE},
    {"part-bin", "M18 20h76v8H18zM45 28l1 32M67 28l-1 32", NONE, LINE},
    {"part-box", "M26 28l30-12 30 12v26L56 64 26 54z", 0xd7e6f7, LINE},
    {"part-box", "M26 28l30 11 30-11M56 39v25", NONE, LINE},
    {"part-bracket", "M30 12h12v36h40v12H30z", 0xdfe3e7, LINE},
    {"part-bracket", "O36 24 3", NONE, LINE},
    {"part-bracket", "O68 54 3", NONE, LINE},
    {"part-bracket", "M42 30l18 18", NONE, LINE},
    {"part-enclosure", "R20 22 72 34 4", 0xdfe3e7, LINE},
    {"part-enclosure", "R28 29 30 16 0", 0xffffff, LINE},
    {"part-enclosure", "O74 38 6", 0xffffff, LINE},
    {"part-shelf", "M36 8h40v56H36zM36 26h40M36 44h40", 0xe5d8bf, LINE},
    {"part-stand", "M28 60h56M40 60l14-44 8 2-10 42M48 46h24v8H46", 0xd7e6f7, LINE},
    {"tool-cut_from_stock", "M4 22 26 34.7 48 22 26 9.3z", 0xe5d8bf, LINE},
    {"tool-cut_from_stock", "M4 22V25L26 37.7 48 25V22L26 34.7z", 0xcdb88f, LINE},
    {"tool-cut_from_stock", "M30 11.6 14 20.8M36 15.1 20 24.3M42 18.5 26 27.7", NONE, 0xcdb88f},
    {"tool-cut_from_stock", "M4 22 15 28.3 27 21.4 16 15.1z", 0x9cc3ee, LINE},
    {"tool-cut_from_stock", "M10.5 22.6 20.5 20.8M18 19.2l2.5 1.6-2 2", NONE, 0xe8590c},
    {"tool-metal_bar", "M45 28 32.9 35 32.9 32 45 25z", 0xd4d9de, LINE},
    {"tool-metal_bar", "M32.9 35 6.9 20 6.9 17 32.9 32z", 0xb7bfc7, LINE},
    {"tool-metal_bar", "M19.1 10 45 25 32.9 32 6.9 17z", 0xeaeef1, LINE},
    {"tool-metal_bar", "M8 28 26 38.4M21.4 38.3 26 38.4 24.1 34.6", NONE, 0xe8590c},
    {"tool-tolerance", "M8 20h10v18H8zM34 20h10v18H34z", 0xd4d9de, LINE},
    {"tool-tolerance", "M18 29h16M21.5 26 18 29l3.5 3M30.5 26l3.5 3-3.5 3", NONE, 0xe8590c},
    {"tool-tolerance", "M26 4v12M20 10h12M20 19h12", NONE, LINE},
    {"tool-mark_machined", "M8 24 30 14 48 22 26 33z", 0xb0e3b8, LINE},
    {"tool-mark_machined", "M8 24 26 33V38L8 29zM26 33 48 22V27L26 38z", 0xd4d9de, LINE},
    {"tool-mark_machined", "M21 13 27 23 36 5M21 13H33", NONE, 0xe8590c},
    {"stock-bar", "M79.1 51 60.9 61.5 60.9 57 79.1 46.5z", 0xd4d9de, LINE},
    {"stock-bar", "M60.9 61.5 22 39 22 34.5 60.9 57z", 0xb7bfc7, LINE},
    {"stock-bar", "M40.2 24 79.1 46.5 60.9 57 22 34.5z", 0xeaeef1, LINE},
    {"stock-plate", "M80.3 42 46.5 61.5 46.5 58.5 80.3 39z", 0xd4d9de, LINE},
    {"stock-plate", "M46.5 61.5 15.4 43.5 15.4 40.5 46.5 58.5z", 0xb7bfc7, LINE},
    {"stock-plate", "M49.2 21 80.3 39 46.5 58.5 15.4 40.5z", 0xeaeef1, LINE},
    {"stock-round", "M27.7 33 28.1 29 29.6 24.8 31.8 20.9 34.8 17.4 38 15 41.2 13.8 44.2 13.8 46.4 15.1 80.4 34.8 82.8 36.2 84.2 38.5 84.8 42 84.2 46 82.8 50.2 80.4 54.2 77.6 57.6 74.3 60 71.2 61.2 68.3 61.2 65.9 59.8 29.6 38.8 28.1 36.5z", 0xb7bfc7, LINE},
    {"stock-round", "M31.8 20.9 34.8 17.4 38 15 41.2 13.8 44.2 13.8 46.4 15.1 80.4 34.8 77.6 34.8 74.3 36 71.2 38.4 68.3 41.8z", 0xeaeef1, LINE},
    {"stock-round", "M63.9 54 64.6 50 65.9 45.8 68.3 41.8 71.2 38.4 74.3 36 77.6 34.8 80.4 34.8 82.8 36.2 84.2 38.5 84.8 42 84.2 46 82.8 50.2 80.4 54.2 77.6 57.6 74.3 60 71.2 61.2 68.3 61.2 65.9 59.8 64.6 57.4z", 0xd4d9de, LINE},
    {"stock-square", "M82.1 55.5 66.7 64.5 66.7 46.5 82.1 37.5z", 0xd4d9de, LINE},
    {"stock-square", "M66.7 64.5 30.2 43.5 30.2 25.5 66.7 46.5z", 0xb7bfc7, LINE},
    {"stock-square", "M45.8 16.5 82.1 37.5 66.7 46.5 30.2 25.5z", 0xeaeef1, LINE},
    {"stock-tube", "M82.1 55.5 66.7 64.5 66.7 46.5 82.1 37.5z", 0xd4d9de, LINE},
    {"stock-tube", "M66.7 64.5 30.2 43.5 30.2 25.5 66.7 46.5z", 0xb7bfc7, LINE},
    {"stock-tube", "M45.8 16.5 82.1 37.5 66.7 46.5 30.2 25.5z", 0xeaeef1, LINE},
    {"stock-tube", "M78.9 53.7 69.8 58.8 69.8 48.3 78.9 43.2z", 0x5d666f, LINE},
    {"stock-angle", "M84.8 54 80.9 56.2 80.9 33.8 84.8 31.5z", 0xd4d9de, LINE},
    {"stock-angle", "M80.9 56.2 44.5 35.2 44.5 12.8 80.9 33.8z", 0xb7bfc7, LINE},
    {"stock-angle", "M48.3 10.5 84.8 31.5 80.9 33.8 44.5 12.8z", 0xeaeef1, LINE},
    {"stock-angle", "M80.9 56.2 63.9 66 63.9 61.5 80.9 51.8z", 0xd4d9de, LINE},
    {"stock-angle", "M63.9 66 27.7 45 27.7 40.5 63.9 61.5z", 0xb7bfc7, LINE},
    {"stock-angle", "M44.5 30.8 80.9 51.8 63.9 61.5 27.7 40.5z", 0xeaeef1, LINE},
    {"tool-draft", "M12 26 25.3 33.7 25.3 25.3 15 15.6z", 0x9cc3ee, LINE},
    {"tool-draft", "M25.3 33.7 38.7 26 35.6 15.6 25.3 25.3z", 0xf7b98b, 0xe8894a},
    {"tool-draft", "M15 15.6 25.3 25.3 35.6 15.6 25.3 9.9z", 0xb5d5f7, LINE},
    {"tool-draft", "M44 22V6M40.5 10 44 6 47.5 10", NONE, 0xe8590c},
    {"tool-extrude", "M15 11 25.9 17.3 36.8 11 25.9 4.7z", 0xb5d5f7, LINE},
    {"tool-extrude", "M15 25 25.9 31.3 25.9 17.3 15 11z", 0x9cc3ee, LINE},
    {"tool-extrude", "M25.9 31.3 36.8 25 36.8 11 25.9 17.3z", 0x7fb0e4, LINE},
    {"tool-extrude", "M15 25 25.9 31.3 36.8 25 25.9 18.7z", NONE, 0xe8590c},
    {"tool-fillet", "M27.1 31 27.1 24 39.2 17 39.2 24z", 0x7fb0e4, LINE},
    {"tool-fillet", "M21.1 13.5 15 10 27.1 3 33.2 6.5z", 0xb5d5f7, LINE},
    {"tool-fillet", "M23.3 15.2 21.1 13.5 33.2 6.5 35.4 8.2z", 0xb5d5f7, LINE},
    {"tool-fillet", "M27.1 24 26.6 21 38.8 14 39.2 17z", 0x7fb0e4, LINE},
    {"tool-fillet", "M25.3 17.9 23.3 15.2 35.4 8.2 37.4 10.9z", 0xb5d5f7, LINE},
    {"tool-fillet", "M26.6 21 25.3 17.9 37.4 10.9 38.8 14z", 0x7fb0e4, LINE},
    {"tool-fillet", "M15 24 27.1 31 27.1 24 26.6 21 25.3 17.9 23.3 15.2 21.1 13.5 15 10z", 0x9cc3ee, LINE},
    {"tool-fillet", "M27.1 24 26.6 21 38.8 14 39.2 17z", 0xf7b98b, 0xe8894a},
    {"tool-fillet", "M26.6 21 25.3 17.9 37.4 10.9 38.8 14z", 0xf7b98b, 0xe8894a},
    {"tool-fillet", "M25.3 17.9 23.3 15.2 35.4 8.2 37.4 10.9z", 0xf7b98b, 0xe8894a},
    {"tool-fillet", "M23.3 15.2 21.1 13.5 33.2 6.5 35.4 8.2z", 0xf7b98b, 0xe8894a},
    {"tool-fillet", "M21.1 13.5 27.1 17 27.1 24", NONE, LINE},
    {"tool-fillet", "M27.1 17 39.2 10", NONE, LINE},
    {"tool-edge_profile", "M12 24 25.3 31.7 25.3 23.3 12 15.6z", 0x9cc3ee, LINE},
    {"tool-edge_profile", "M25.3 31.7 38.7 24 38.7 15.6 25.3 23.3z", 0x7fb0e4, LINE},
    {"tool-edge_profile", "M12 15.6 25.3 23.3 38.7 15.6 25.3 7.9z", 0xb5d5f7, LINE},
    {"tool-edge_profile", "M12 19.6 25.3 27.3 38.7 19.6", NONE, 0xe8590c},
    {"tool-edge_profile", "M25.3 23.3 25.3 27.3 29 25.2 29 21.2z", 0xf7b98b, 0xe8894a},
    {"tool-fit", "M14 6h28v28H14z", 0xd9dde2, LINE},
    {"tool-fit", "O28 20 10", 0xf1f3f5, LINE},
    {"tool-fit", "O28 20 8", 0xf7b98b, 0xe8590c},
    {"tool-print_features", "M8 28h40v6H8z", 0x9cc3ee, LINE},
    {"tool-print_features", "M14 28V10h5l3 4h-3v14z", 0xb5d5f7, LINE},
    {"tool-print_features", "M30 28 36 24 30 20 36 16 30 12 36 8", NONE, 0xe8590c},
    {"tool-gear", "M39 20.9 38.7 22.6 40.9 25.4 39.9 27.3 36.4 27.1 35.1 28.4 35.3 31.9 33.4 32.9 30.6 30.7 28.9 31 26.9 34 24.7 33.6 23.8 30.2 22.3 29.4 18.9 30.6 17.4 29.1 18.6 25.7 17.8 24.2 14.4 23.3 14 21.1 17 19.1 17.3 17.4 15.1 14.6 16.1 12.7 19.6 12.9 20.9 11.6 20.7 8.1 22.6 7.1 25.4 9.3 27.1 9 29.1 6 31.3 6.4 32.2 9.8 33.7 10.6 37.1 9.4 38.6 10.9 37.4 14.3 38.2 15.8 41.6 16.7 42 18.9z", 0x9cc3ee, LINE},
    {"tool-gear", "O28 20 4.5", 0xf1f3f5, LINE},
    {"tool-hole", "M12 15.6 25.3 23.3 38.7 15.6 25.3 7.9z", 0xb5d5f7, LINE},
    {"tool-hole", "M12 24 25.3 31.7 25.3 23.3 12 15.6z", 0x9cc3ee, LINE},
    {"tool-hole", "M25.3 31.7 38.7 24 38.7 15.6 25.3 23.3z", 0x7fb0e4, LINE},
    {"tool-hole", "M28.7 17.6 29.4 17.1 29.9 16.5 30.1 15.9 30.1 15.3 29.9 14.7 29.4 14.1 28.7 13.6 27.9 13.3 26.9 13 25.9 12.8 24.8 12.8 23.8 13 22.8 13.3 21.9 13.6 21.3 14.1 20.8 14.7 20.6 15.3 20.6 15.9 20.8 16.5 21.3 17.1 21.9 17.6 22.8 17.9 23.8 18.2 24.8 18.4 25.9 18.4 26.9 18.2 27.9 17.9z", 0xf7b98b, 0xe8894a},
    {"tool-insert", "M11 13 22.3 19.5 33.5 13 22.3 6.5z", 0xb5d5f7, LINE},
    {"tool-insert", "M11 26 22.3 32.5 22.3 19.5 11 13z", 0x9cc3ee, LINE},
    {"tool-insert", "M22.3 32.5 33.5 26 33.5 13 22.3 19.5z", 0x7fb0e4, LINE},
    {"tool-insert", "O44 10 7", 0x2b8a3e, 0x2b8a3e},
    {"tool-insert", "M44 6v8M40 10h8", NONE, 0xffffff},
    {"tool-loft", "M12 30 26 36 40 30 33 10H19z", 0x9cc3ee, LINE},
    {"tool-loft", "M26 36 40 30 33 10H26z", 0x7fb0e4, 0x7fb0e4},
    {"tool-loft", "M12 30 26 36 40 30 33 10H19z", NONE, LINE},
    {"tool-loft", "O26 10 7", 0xb5d5f7, LINE},
    {"tool-loft", "M12 30 19 10M40 30 33 10M12 30 26 36 40 30", NONE, 0xe8590c},
    {"tool-mirror", "M6 12 14.6 17 23.2 12 14.6 7z", 0xb5d5f7, LINE},
    {"tool-mirror", "M6 26 14.6 31 14.6 17 6 12z", 0x9cc3ee, LINE},
    {"tool-mirror", "M14.6 31 23.2 26 23.2 12 14.6 17z", 0x7fb0e4, LINE},
    {"tool-mirror", "M32.8 12 41.4 17 50 12 41.4 7z", 0xf7b98b, LINE},
    {"tool-mirror", "M32.8 12 32.8 26 41.4 31 41.4 17z", 0xe8894a, LINE},
    {"tool-mirror", "M41.4 31 50 26 50 12 41.4 17z", 0xf0a068, LINE},
    {"tool-mirror", "M28 3V7M28 10V14M28 17V21M28 24V28M28 31V35", NONE, 0x1f6fd0},
    {"tool-pattern", "M5 10 11.1 13.5 17.1 10 11.1 6.5z", 0xf7b98b, LINE},
    {"tool-pattern", "M5 17 11.1 20.5 11.1 13.5 5 10z", 0xf0a068, LINE},
    {"tool-pattern", "M11.1 20.5 17.1 17 17.1 10 11.1 13.5z", 0xe8894a, LINE},
    {"tool-pattern", "M20 17 26.1 20.5 32.1 17 26.1 13.5z", 0xb5d5f7, LINE},
    {"tool-pattern", "M20 24 26.1 27.5 26.1 20.5 20 17z", 0x9cc3ee, LINE},
    {"tool-pattern", "M26.1 27.5 32.1 24 32.1 17 26.1 20.5z", 0x7fb0e4, LINE},
    {"tool-pattern", "M35 24 41.1 27.5 47.1 24 41.1 20.5z", 0xb5d5f7, LINE},
    {"tool-pattern", "M35 31 41.1 34.5 41.1 27.5 35 24z", 0x9cc3ee, LINE},
    {"tool-pattern", "M41.1 34.5 47.1 31 47.1 24 41.1 27.5z", 0x7fb0e4, LINE},
    {"tool-revolve", "M20 6H36C36 12 32 14 32 18C32 23 38 26 38 31H18C18 26 24 23 24 18C24 14 20 12 20 6z", 0x9cc3ee, LINE},
    {"tool-revolve", "M28 6H36C36 12 32 14 32 18C32 23 38 26 38 31H28z", 0x7fb0e4, 0x7fb0e4},
    {"tool-revolve", "M20 6H36C36 12 32 14 32 18C32 23 38 26 38 31H18C18 26 24 23 24 18C24 14 20 12 20 6z", NONE, LINE},
    {"tool-revolve", "M28 2V35", NONE, LINE},
    {"tool-revolve", "M12 30C12 38 44 38 44 30M41 29l3 1 1-3", NONE, 0xe8590c},
    {"tool-shell", "M12 24 25.3 31.7 25.3 23.3 12 15.6z", 0x9cc3ee, LINE},
    {"tool-shell", "M25.3 31.7 38.7 24 38.7 15.6 25.3 23.3z", 0x7fb0e4, LINE},
    {"tool-shell", "M12 15.6 25.3 23.3 38.7 15.6 25.3 7.9z", 0xb5d5f7, LINE},
    {"tool-shell", "M15.5 15.6 25.3 21.3 35.2 15.6 25.3 9.9z", 0xf7b98b, 0xe8894a},
    {"tool-split", "M10 26 22 33 22 23 10 16z", 0x9cc3ee, LINE},
    {"tool-split", "M10 16 22 23 26 20.7 14 13.7z", 0xb5d5f7, LINE},
    {"tool-split", "M28 23 40 30 40 20 28 13z", 0x7fb0e4, LINE},
    {"tool-split", "M28 13 40 20 44 17.7 32 10.7z", 0xb5d5f7, LINE},
    {"tool-split", "M22 26h6M22 20h6", NONE, 0xe8590c},
    {"tool-sketch", "M8 24 25.3 34 42.6 24 25.3 14z", 0xe3effc, LINE},
    {"tool-sketch", "M17.7 23.4 26.4 28.4 32.9 24.6 24.2 19.6z", NONE, 0x1f6fd0},
    {"tool-sketch", "M36 12l9-9 3 3-9 9-4 1z", 0xf0a068, LINE},
    {"tool-sweep", "M6 31C6 14 20 8 38 8V18C24 18 15 21 15 31z", 0x9cc3ee, LINE},
    {"tool-sweep", "M6 31C6 34 15 34 15 31C15 28 6 28 6 31z", 0x7fb0e4, LINE},
    {"tool-sweep", "O38 13 5", 0xb5d5f7, LINE},
    {"tool-sweep", "M10.5 37V31C10.5 18 22 13 38 13H50M47 10l3 3-3 3", NONE, 0xe8590c},
    {"drawer-even", "M24 5h48v54H24z", 0xd8cdb8, 0x6b7278},
    {"drawer-even", "M27 8h42v15H27zM27 24.5h42v15H27zM27 41h42v15H27z", 0xf3ead6, 0x6b7278},
    {"drawer-even", "M42 15.5h12M42 32h12M42 48.5h12", NONE, 0x444444},
    {"drawer-graduated", "M24 5h48v54H24z", 0xd8cdb8, 0x6b7278},
    {"drawer-graduated", "M27 8h42v10H27zM27 19.5h42v15H27zM27 36h42v20H27z", 0xf3ead6, 0x6b7278},
    {"drawer-graduated", "M42 13h12M42 27h12M42 46h12", NONE, 0x444444},
    {"drawer-inset", "M14 8h8v36h-8zM74 8h8v36h-8zM22 8h52v4H22z", 0xd8cdb8, 0x6b7278},
    {"drawer-inset", "M24 36h48v8H24z", 0x8db9ec, 0x1f6fd0},
    {"drawer-overlay", "M14 8h8v36h-8zM74 8h8v36h-8zM22 8h52v4H22z", 0xd8cdb8, 0x6b7278},
    {"drawer-overlay", "M17 46h62v8H17z", 0x8db9ec, 0x1f6fd0},
    {"tool-cabinet", "M10 5h36v30H10z", 0xe5d8bf, LINE},
    {"tool-cabinet", "M14 9h28v22H14z", 0x9cc3ee, LINE},
    {"tool-cabinet", "M10 9h36M10 31h36", NONE, LINE},
    {"tool-drawers", "M10 5h36v30H10z", 0xe5d8bf, LINE},
    {"tool-drawers", "M13 8h30v7H13zM13 16.5h30v7H13z", 0xf3ead6, LINE},
    {"tool-drawers", "M8 25h40v8H8z", 0x9cc3ee, LINE},
    {"tool-drawers", "M25 11.5h6M25 20h6M24 29h8", NONE, 0xe8590c},
    {"tool-glue_up", "M5 14 16 8 26 13.8 15 19.8z", 0xe5d8bf, LINE},
    {"tool-glue_up", "M15 19.8 26 13.8 36 19.6 25 25.6z", 0x9cc3ee, LINE},
    {"tool-glue_up", "M25 25.6 36 19.6 46 25.4 35 31.4z", 0xe5d8bf, LINE},
    {"tool-glue_up", "M5 14v3L35 34.4v-3zM35 31.4 46 25.4v3L35 34.4z", 0xcdb88f, LINE},
    {"joint-box", "M12 10h40v9H40v9h12v9H40v9h12v10H12z", 0xe5d8bf, LINE},
    {"joint-box", "M94 10H66v9H54v9h12v9H54v9h12v10h28z", 0xcbb894, LINE},
    {"joint-dado", "M14 12h20v12h10v14H34v16H14z", 0xe5d8bf, LINE},
    {"joint-dado", "M36 25h56v12H36z", 0xcbb894, LINE},
    {"joint-dado", "M34 24h-7v14h7", 0xf1f3f5, LINE},
    {"joint-dowel", "M12 10h26v46H12z", 0xe5d8bf, LINE},
    {"joint-dowel", "M64 10h28v46H64z", 0xcbb894, LINE},
    {"joint-dowel", "M44 20h14v6H44zM44 40h14v6H44z", 0xb89a78, LINE},
    {"joint-dowel", "O32 23 3.5", 0x8f7f60, LINE},
    {"joint-dowel", "O32 43 3.5", 0x8f7f60, LINE},
    {"joint-pocket", "M12 10h16v46H12z", 0xe5d8bf, LINE},
    {"joint-pocket", "M28 20h64v26H28z", 0xcbb894, LINE},
    {"joint-pocket", "M62 20h16L40 37l-5-3z", 0xf1f3f5, LINE},
    {"joint-pocket", "M70 22L20 38", NONE, 0x343a40},
    {"joint-rabbet", "M14 54V14h10v12h10v28z", 0xe5d8bf, LINE},
    {"joint-rabbet", "M28 12h64v12H28z", 0xcbb894, LINE},
    {"joint-tenon", "M12 8h24v50H12z", 0xe5d8bf, LINE},
    {"joint-tenon", "M22 24h14v18H22z", 0x8f7f60, LINE},
    {"joint-tenon", "M60 16h34v34H60z", 0xcbb894, LINE},
    {"joint-tenon", "M44 25h16v16H44z", 0xe8c9a0, LINE},
    {"tool-exploded_view", "M4 5h9v30H4z", 0xe5d8bf, LINE},
    {"tool-exploded_view", "M44 5h9v30h-9z", 0xe5d8bf, LINE},
    {"tool-exploded_view", "M21 16h15v8H21z", 0x9cc3ee, LINE},
    {"tool-exploded_view", "M20 9h-5M17.5 6.5l-2.5 2.5 2.5 2.5M37 9h5M39.5 6.5l2.5 2.5-2.5 2.5", NONE, 0xe8590c},
    {"tool-turning", "M20 3h12v9c-1 2 2 4 1 7c-2 5 1 9-2 13h-4c-3-4 0-8-2-13c-1-3 2-5 1-7H20z", 0xe5d8bf, LINE},
    {"tool-turning", "M26 1v35", NONE, 0xe8590c},
    {"tool-text", "M4 27 14 21h38L42 27z", 0x9cc3ee, LINE},
    {"tool-text", "M4 27h38v8H4zM42 27 52 21v8L42 35z", 0xe5d8bf, LINE},
    {"tool-text", "M20 20 27 4h3l7 16h-4l-1.8-4.5h-5.4L24 20zM27.2 12.2h2.6L28.5 9z", 0xe8590c, NONE},
    {"tool-engrave", "M4 9h48v23H4z", 0xe5d8bf, LINE},
    {"tool-engrave", "M9 9v11M14 9v6M19 9v8M24 9v6M29 9v11M34 9v6M39 9v8M44 9v6M49 9v11", NONE, 0xe8590c},
    {"tool-inlay", "M4 21 14 13h38L42 21zM4 21h38v13H4zM42 21 52 13v13L42 34z", 0xe5d8bf, LINE},
    {"tool-inlay", "M28 14.5l3 2 6 .5-6 .8-3 2.2-3-2.2-6-.8 6-.5z", 0x8f7f60, LINE},
    {"tool-inlay", "M28 2l3 2 6 .5-6 .8L28 7.5l-3-2.2-6-.8 6-.5z", 0x9cc3ee, LINE},
    {"tool-board", "R6 8 44 24 4", 0xbfe3cb, LINE},
    {"tool-board", "O12 14 2", 0xffffff, LINE},
    {"tool-board", "O44 26 2", 0xffffff, LINE},
    {"tool-board", "M19 25h9l6-9h9", NONE, 0xc4782f},
    {"tool-place_part", "R6 18 44 18 3", 0xbfe3cb, LINE},
    {"tool-place_part", "M20 5h16v12H20z", 0x5b6268, LINE},
    {"tool-place_part", "M28 20v9M24.5 25.5l3.5 4 3.5-4", NONE, 0x1f6fd0},
    {"tool-route", "R6 6 44 28 3", 0xbfe3cb, LINE},
    {"tool-route", "M14 26h12l9-12h8", NONE, 0xc4782f},
    {"tool-route", "O14 26 3", 0xd9924a, LINE},
    {"tool-route", "O43 14 3", 0xd9924a, LINE},
    {"tool-design_check", "R6 6 38 26 3", 0xbfe3cb, LINE},
    {"tool-design_check", "M12 13h12l6 7h8", NONE, 0xc4782f},
    {"tool-design_check", "O41 27 9", 0xffffff, LINE},
    {"tool-design_check", "M36.5 27l3.5 3.5 6-7", NONE, 0x2f9e44},
    {"board-draw", "R35 14 100 56 10", 0xbfe3cb, LINE},
    {"board-draw", "M52 30L80 30L92 42L118 42M52 54L90 54", NONE, 0xc4782f},
    {"board-draw", "O52 30 4.5", 0xd9924a, 0x6b4a20},
    {"board-draw", "O118 42 4.5", 0xd9924a, 0x6b4a20},
    {"board-draw", "O52 54 4.5", 0xd9924a, 0x6b4a20},
    {"board-draw", "O90 54 4.5", 0xd9924a, 0x6b4a20},
    {"board-kicad", "M28 10h52v64H28z", 0xffffff, LINE},
    {"board-kicad", "M84 42h4M92 42h4M100 42h4", NONE, 0x7c3aed},
    {"board-kicad", "R108 22 42 40 0", 0xd5d9dd, LINE},
    {"board-kicad", "M116 30h14v12h-14z", 0x80878e, LINE},
    {"board-proto", "R24 10 122 64 0", 0xfbf8f0, 0xb9b2a0},
    {"board-proto", "M24 38h122v8H24z", 0xece6d6, 0xece6d6},
    {"board-proto", "M31 16h2v2h-2zM40 16h2v2h-2zM49 16h2v2h-2zM58 16h2v2h-2zM67 16h2v2h-2zM76 16h2v2h-2zM85 16h2v2h-2zM94 16h2v2h-2zM103 16h2v2h-2zM112 16h2v2h-2zM121 16h2v2h-2zM130 16h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M31 24h2v2h-2zM40 24h2v2h-2zM49 24h2v2h-2zM58 24h2v2h-2zM67 24h2v2h-2zM76 24h2v2h-2zM85 24h2v2h-2zM94 24h2v2h-2zM103 24h2v2h-2zM112 24h2v2h-2zM121 24h2v2h-2zM130 24h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M31 31h2v2h-2zM40 31h2v2h-2zM49 31h2v2h-2zM58 31h2v2h-2zM67 31h2v2h-2zM76 31h2v2h-2zM85 31h2v2h-2zM94 31h2v2h-2zM103 31h2v2h-2zM112 31h2v2h-2zM121 31h2v2h-2zM130 31h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M31 48h2v2h-2zM40 48h2v2h-2zM49 48h2v2h-2zM58 48h2v2h-2zM67 48h2v2h-2zM76 48h2v2h-2zM85 48h2v2h-2zM94 48h2v2h-2zM103 48h2v2h-2zM112 48h2v2h-2zM121 48h2v2h-2zM130 48h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M31 56h2v2h-2zM40 56h2v2h-2zM49 56h2v2h-2zM58 56h2v2h-2zM67 56h2v2h-2zM76 56h2v2h-2zM85 56h2v2h-2zM94 56h2v2h-2zM103 56h2v2h-2zM112 56h2v2h-2zM121 56h2v2h-2zM130 56h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M31 64h2v2h-2zM40 64h2v2h-2zM49 64h2v2h-2zM58 64h2v2h-2zM67 64h2v2h-2zM76 64h2v2h-2zM85 64h2v2h-2zM94 64h2v2h-2zM103 64h2v2h-2zM112 64h2v2h-2zM121 64h2v2h-2zM130 64h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"board-proto", "M52 27h36", NONE, 0xd9a400},
    {"proto-breadboard", "R24 8 122 68 3", 0xfbf8f0, 0xb9b2a0},
    {"proto-breadboard", "M28 21h114M28 74h114", NONE, 0xd64545},
    {"proto-breadboard", "M28 13h114M28 66h114", NONE, 0x3b6fd0},
    {"proto-breadboard", "M24 40h122v5H24z", 0xece6d6, 0xece6d6},
    {"proto-breadboard", "M33 16h2v2h-2zM42 16h2v2h-2zM51 16h2v2h-2zM60 16h2v2h-2zM69 16h2v2h-2zM78 16h2v2h-2zM87 16h2v2h-2zM96 16h2v2h-2zM105 16h2v2h-2zM114 16h2v2h-2zM123 16h2v2h-2zM132 16h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 25h2v2h-2zM42 25h2v2h-2zM51 25h2v2h-2zM60 25h2v2h-2zM69 25h2v2h-2zM78 25h2v2h-2zM87 25h2v2h-2zM96 25h2v2h-2zM105 25h2v2h-2zM114 25h2v2h-2zM123 25h2v2h-2zM132 25h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 30h2v2h-2zM42 30h2v2h-2zM51 30h2v2h-2zM60 30h2v2h-2zM69 30h2v2h-2zM78 30h2v2h-2zM87 30h2v2h-2zM96 30h2v2h-2zM105 30h2v2h-2zM114 30h2v2h-2zM123 30h2v2h-2zM132 30h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 35h2v2h-2zM42 35h2v2h-2zM51 35h2v2h-2zM60 35h2v2h-2zM69 35h2v2h-2zM78 35h2v2h-2zM87 35h2v2h-2zM96 35h2v2h-2zM105 35h2v2h-2zM114 35h2v2h-2zM123 35h2v2h-2zM132 35h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 47h2v2h-2zM42 47h2v2h-2zM51 47h2v2h-2zM60 47h2v2h-2zM69 47h2v2h-2zM78 47h2v2h-2zM87 47h2v2h-2zM96 47h2v2h-2zM105 47h2v2h-2zM114 47h2v2h-2zM123 47h2v2h-2zM132 47h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 52h2v2h-2zM42 52h2v2h-2zM51 52h2v2h-2zM60 52h2v2h-2zM69 52h2v2h-2zM78 52h2v2h-2zM87 52h2v2h-2zM96 52h2v2h-2zM105 52h2v2h-2zM114 52h2v2h-2zM123 52h2v2h-2zM132 52h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 57h2v2h-2zM42 57h2v2h-2zM51 57h2v2h-2zM60 57h2v2h-2zM69 57h2v2h-2zM78 57h2v2h-2zM87 57h2v2h-2zM96 57h2v2h-2zM105 57h2v2h-2zM114 57h2v2h-2zM123 57h2v2h-2zM132 57h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-breadboard", "M33 69h2v2h-2zM42 69h2v2h-2zM51 69h2v2h-2zM60 69h2v2h-2zM69 69h2v2h-2zM78 69h2v2h-2zM87 69h2v2h-2zM96 69h2v2h-2zM105 69h2v2h-2zM114 69h2v2h-2zM123 69h2v2h-2zM132 69h2v2h-2z", 0x4a4f55, 0x4a4f55},
    {"proto-perfboard", "R24 8 122 68 2", 0xd9b98a, LINE},
    {"proto-perfboard", "M31.5 12.5h5v5h-5zM40.5 12.5h5v5h-5zM49.5 12.5h5v5h-5zM58.5 12.5h5v5h-5zM67.5 12.5h5v5h-5zM76.5 12.5h5v5h-5zM85.5 12.5h5v5h-5zM94.5 12.5h5v5h-5zM103.5 12.5h5v5h-5zM112.5 12.5h5v5h-5zM121.5 12.5h5v5h-5zM130.5 12.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 21.5h5v5h-5zM40.5 21.5h5v5h-5zM49.5 21.5h5v5h-5zM58.5 21.5h5v5h-5zM67.5 21.5h5v5h-5zM76.5 21.5h5v5h-5zM85.5 21.5h5v5h-5zM94.5 21.5h5v5h-5zM103.5 21.5h5v5h-5zM112.5 21.5h5v5h-5zM121.5 21.5h5v5h-5zM130.5 21.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 30.5h5v5h-5zM40.5 30.5h5v5h-5zM49.5 30.5h5v5h-5zM58.5 30.5h5v5h-5zM67.5 30.5h5v5h-5zM76.5 30.5h5v5h-5zM85.5 30.5h5v5h-5zM94.5 30.5h5v5h-5zM103.5 30.5h5v5h-5zM112.5 30.5h5v5h-5zM121.5 30.5h5v5h-5zM130.5 30.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 39.5h5v5h-5zM40.5 39.5h5v5h-5zM49.5 39.5h5v5h-5zM58.5 39.5h5v5h-5zM67.5 39.5h5v5h-5zM76.5 39.5h5v5h-5zM85.5 39.5h5v5h-5zM94.5 39.5h5v5h-5zM103.5 39.5h5v5h-5zM112.5 39.5h5v5h-5zM121.5 39.5h5v5h-5zM130.5 39.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 48.5h5v5h-5zM40.5 48.5h5v5h-5zM49.5 48.5h5v5h-5zM58.5 48.5h5v5h-5zM67.5 48.5h5v5h-5zM76.5 48.5h5v5h-5zM85.5 48.5h5v5h-5zM94.5 48.5h5v5h-5zM103.5 48.5h5v5h-5zM112.5 48.5h5v5h-5zM121.5 48.5h5v5h-5zM130.5 48.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 57.5h5v5h-5zM40.5 57.5h5v5h-5zM49.5 57.5h5v5h-5zM58.5 57.5h5v5h-5zM67.5 57.5h5v5h-5zM76.5 57.5h5v5h-5zM85.5 57.5h5v5h-5zM94.5 57.5h5v5h-5zM103.5 57.5h5v5h-5zM112.5 57.5h5v5h-5zM121.5 57.5h5v5h-5zM130.5 57.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-perfboard", "M31.5 66.5h5v5h-5zM40.5 66.5h5v5h-5zM49.5 66.5h5v5h-5zM58.5 66.5h5v5h-5zM67.5 66.5h5v5h-5zM76.5 66.5h5v5h-5zM85.5 66.5h5v5h-5zM94.5 66.5h5v5h-5zM103.5 66.5h5v5h-5zM112.5 66.5h5v5h-5zM121.5 66.5h5v5h-5zM130.5 66.5h5v5h-5z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "R24 8 122 68 2", 0xd9b98a, LINE},
    {"proto-stripboard", "M28 11.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 13h2v2h-2zM42 13h2v2h-2zM51 13h2v2h-2zM60 13h2v2h-2zM69 13h2v2h-2zM78 13h2v2h-2zM87 13h2v2h-2zM96 13h2v2h-2zM105 13h2v2h-2zM114 13h2v2h-2zM123 13h2v2h-2zM132 13h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 20.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 22h2v2h-2zM42 22h2v2h-2zM51 22h2v2h-2zM60 22h2v2h-2zM69 22h2v2h-2zM78 22h2v2h-2zM87 22h2v2h-2zM96 22h2v2h-2zM105 22h2v2h-2zM114 22h2v2h-2zM123 22h2v2h-2zM132 22h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 29.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 31h2v2h-2zM42 31h2v2h-2zM51 31h2v2h-2zM60 31h2v2h-2zM69 31h2v2h-2zM78 31h2v2h-2zM87 31h2v2h-2zM96 31h2v2h-2zM105 31h2v2h-2zM114 31h2v2h-2zM123 31h2v2h-2zM132 31h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 38.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 40h2v2h-2zM42 40h2v2h-2zM51 40h2v2h-2zM60 40h2v2h-2zM69 40h2v2h-2zM78 40h2v2h-2zM87 40h2v2h-2zM96 40h2v2h-2zM105 40h2v2h-2zM114 40h2v2h-2zM123 40h2v2h-2zM132 40h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 47.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 49h2v2h-2zM42 49h2v2h-2zM51 49h2v2h-2zM60 49h2v2h-2zM69 49h2v2h-2zM78 49h2v2h-2zM87 49h2v2h-2zM96 49h2v2h-2zM105 49h2v2h-2zM114 49h2v2h-2zM123 49h2v2h-2zM132 49h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 56.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 58h2v2h-2zM42 58h2v2h-2zM51 58h2v2h-2zM60 58h2v2h-2zM69 58h2v2h-2zM78 58h2v2h-2zM87 58h2v2h-2zM96 58h2v2h-2zM105 58h2v2h-2zM114 58h2v2h-2zM123 58h2v2h-2zM132 58h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-stripboard", "M28 65.5h114v5H28z", 0xc4782f, 0x8a5320},
    {"proto-stripboard", "M33 67h2v2h-2zM42 67h2v2h-2zM51 67h2v2h-2zM60 67h2v2h-2zM69 67h2v2h-2zM78 67h2v2h-2zM87 67h2v2h-2zM96 67h2v2h-2zM105 67h2v2h-2zM114 67h2v2h-2zM123 67h2v2h-2zM132 67h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-buspattern", "R24 8 122 68 2", 0xbfe3cb, LINE},
    {"proto-buspattern", "M28 13h114v3H28zM28 68h114v3H28z", 0xc4782f, 0xc4782f},
    {"proto-buspattern", "M32 21h4v19h-4zM32 45h4v19h-4zM41 21h4v19h-4zM41 45h4v19h-4zM50 21h4v19h-4zM50 45h4v19h-4zM59 21h4v19h-4zM59 45h4v19h-4zM68 21h4v19h-4zM68 45h4v19h-4zM77 21h4v19h-4zM77 45h4v19h-4zM86 21h4v19h-4zM86 45h4v19h-4zM95 21h4v19h-4zM95 45h4v19h-4zM104 21h4v19h-4zM104 45h4v19h-4zM113 21h4v19h-4zM113 45h4v19h-4zM122 21h4v19h-4zM122 45h4v19h-4zM131 21h4v19h-4zM131 45h4v19h-4z", 0xc4782f, 0x8a5320},
    {"proto-buspattern", "M33 24h2v2h-2zM42 24h2v2h-2zM51 24h2v2h-2zM60 24h2v2h-2zM69 24h2v2h-2zM78 24h2v2h-2zM87 24h2v2h-2zM96 24h2v2h-2zM105 24h2v2h-2zM114 24h2v2h-2zM123 24h2v2h-2zM132 24h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-buspattern", "M33 31h2v2h-2zM42 31h2v2h-2zM51 31h2v2h-2zM60 31h2v2h-2zM69 31h2v2h-2zM78 31h2v2h-2zM87 31h2v2h-2zM96 31h2v2h-2zM105 31h2v2h-2zM114 31h2v2h-2zM123 31h2v2h-2zM132 31h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-buspattern", "M33 48h2v2h-2zM42 48h2v2h-2zM51 48h2v2h-2zM60 48h2v2h-2zM69 48h2v2h-2zM78 48h2v2h-2zM87 48h2v2h-2zM96 48h2v2h-2zM105 48h2v2h-2zM114 48h2v2h-2zM123 48h2v2h-2zM132 48h2v2h-2z", 0xffffff, 0x8a5320},
    {"proto-buspattern", "M33 55h2v2h-2zM42 55h2v2h-2zM51 55h2v2h-2zM60 55h2v2h-2zM69 55h2v2h-2zM78 55h2v2h-2zM87 55h2v2h-2zM96 55h2v2h-2zM105 55h2v2h-2zM114 55h2v2h-2zM123 55h2v2h-2zM132 55h2v2h-2z", 0xffffff, 0x8a5320},
    {"board-reference", "R40 16 86 50 4", 0xd5d9dd, LINE},
    {"board-reference", "O47 23 3", 0xffffff, LINE},
    {"board-reference", "O47 59 3", 0xffffff, LINE},
    {"board-reference", "O119 23 3", 0xffffff, LINE},
    {"board-reference", "O119 59 3", 0xffffff, LINE},
    {"board-reference", "M116 32h16v16h-16z", 0x9aa1a8, LINE},
    {"board-reference", "M40 74h86M40 70v8M126 70v8", NONE, LINE},
    {"tool-cut_list", "M9 3h38v34H9z", 0xe5d8bf, LINE},
    {"tool-cut_list", "M14 8h9v6h-9zM14 17h9v6h-9zM14 26h9v6h-9z", 0x9cc3ee, LINE},
    {"tool-cut_list", "M28 11h14M28 20h14M28 29h9", NONE, LINE},
    {"tool-job_setup", "M4 24 16 14h36L40 24zM4 24h36v11H4zM40 24 52 14v11L40 35z", 0xe5d8bf, LINE},
    {"tool-job_setup", "M4 24V5M4 24H22M4 24 12 17", NONE, 0xe8590c},
    {"tool-job_setup", "M33 2h8v10l-4 7-4-7z", 0x9cc3ee, LINE},
    {"tool-print_plans", "M14 3h28v24H14z", 0xffffff, LINE},
    {"tool-print_plans", "M6 11h28v26H6z", 0xffffff, LINE},
    {"tool-print_plans", "M11 16h11v8H11z", 0xe5d8bf, LINE},
    {"tool-print_plans", "M11 29h11M26 16v8M22 33h8", NONE, LINE},
    {"mate-fastened", "M8 18h28v7H8z", 0xd4d9de, LINE},
    {"mate-fastened", "M15 8h14v10H15z", 0x9cc3ee, LINE},
    {"mate-fastened", "O19 13 1.6O25 13 1.6", 0x444444, 0x444444},
    {"mate-slider", "M5 20h34v5H5z", 0xd4d9de, LINE},
    {"mate-slider", "M16 12h12v8H16z", 0x9cc3ee, LINE},
    {"mate-slider", "M8 7L36 7", NONE, 0x1f6fd0},
    {"mate-slider", "M38 7L33.2 4.4L33.2 9.6zM6 7L10.8 9.6L10.8 4.4z", 0x1f6fd0, 0x1f6fd0},
    {"mate-revolute", "M8 21h14v5H8z", 0xd4d9de, LINE},
    {"mate-revolute", "M13 24L13 19L32 11L34 15L17 24z", 0x9cc3ee, LINE},
    {"mate-revolute", "O15 21.5 2.4", 0xffffff, LINE},
    {"mate-revolute", "M19.7 4.1L22.6 5.2L25.3 6.8L27.7 8.8L29.7 11.2", NONE, 0x1f6fd0},
    {"mate-revolute", "M31.2 12.6L29.6 7.3L25.9 11z", 0x1f6fd0, 0x1f6fd0},
    {"mate-cylindrical", "M15 9h12v14H15z", 0xd4d9de, LINE},
    {"mate-cylindrical", "M5 13h30v6H5z", 0x9cc3ee, LINE},
    {"mate-cylindrical", "M8 27L30 27", NONE, 0x1f6fd0},
    {"mate-cylindrical", "M32 27L27.2 24.4L27.2 29.6zM6 27L10.8 29.6L10.8 24.4z", 0x1f6fd0, 0x1f6fd0},
    {"mate-cylindrical", "M35.1 11.1L36 11L37.7 11.3L39.2 12.2L40.3 13.5L40.9 15.1L41 16L40.7 17.7L39.8 19.2L38.5 20.3L36 21", NONE, 0x1f6fd0},
    {"mate-cylindrical", "M34 21.3L39.2 23.1L38.3 17.9z", 0x1f6fd0, 0x1f6fd0},
    {"mate-planar", "M4 26L14 12L41 12L31 26z", 0xd4d9de, LINE},
    {"mate-planar", "M15 21L19 15L29 15L25 21z", 0x9cc3ee, LINE},
    {"mate-planar", "M8 7L22 7M33 23L38 15", NONE, 0x1f6fd0},
    {"mate-planar", "M24 7L19.2 4.4L19.2 9.6zM6 7L10.8 9.6L10.8 4.4zM39.1 13.3L34.3 16L38.7 18.8zM31.9 24.7L36.7 22L32.3 19.2z", 0x1f6fd0, 0x1f6fd0},
    {"mate-ball", "M12 28L15 18L29 18L32 28z", 0xd4d9de, LINE},
    {"mate-ball", "M20.5 4h3v6h-3z", 0x9cc3ee, LINE},
    {"mate-ball", "O22 15 6", 0x9cc3ee, LINE},
    {"mate-ball", "M27.2 5.9L30 8.3L31.9 11.4L32.5 15L31.9 18.6M16.8 24.1L14 21.7L12.1 18.6L11.5 15L12.1 11.4", NONE, 0x1f6fd0},
    {"mate-ball", "M31.5 20.6L35 16.3L29.8 15.3zM12.5 9.4L9 13.7L14.2 14.7z", 0x1f6fd0, 0x1f6fd0},
    {"tool-joinery", "M5 6h14v28H5z", 0xe5d8bf, LINE},
    {"tool-joinery", "M12 15h7v10h-7z", 0x8f7f60, LINE},
    {"tool-joinery", "M36 11h15v18H36z", 0xcdb88f, LINE},
    {"tool-joinery", "M27 15h9v10h-9z", 0x9cc3ee, LINE},
    {"tool-joinery", "M30 33h-9M24 30l-3 3 3 3", NONE, 0xe8590c},
    {"tool-testfit", "M5 13 14.5 18.5 24.1 13 14.5 7.5z", 0xb5d5f7, LINE},
    {"tool-testfit", "M5 24 14.5 29.5 14.5 18.5 5 13z", 0x9cc3ee, LINE},
    {"tool-testfit", "M14.5 29.5 24.1 24 24.1 13 14.5 18.5z", 0x7fb0e4, LINE},
    {"tool-testfit", "M30 13 39.5 18.5 49.1 13 39.5 7.5z", 0xf7b98b, LINE},
    {"tool-testfit", "M30 24 39.5 29.5 39.5 18.5 30 13z", 0xf0a068, LINE},
    {"tool-testfit", "M39.5 29.5 49.1 24 49.1 13 39.5 18.5z", 0xe8894a, LINE},
    {"tool-testfit", "M25 8l3 4 6-8", NONE, 0x2b8a3e},
    {"type-elec", "R72 20 136 72 5", 0xbfe3cb, LINE},
    {"type-elec", "R118 40 44 30 0", 0x5b6268, LINE},
    {"type-elec", "M118 46h-24v-12M118 56h-34M118 64h-20v14M162 46h24v-12M162 56h34M162 64h20v14", NONE, 0xc98a2b},
    {"type-elec", "O94 32 4", 0xffffff, LINE},
    {"type-elec", "O82 56 4", 0xffffff, LINE},
    {"type-elec", "O98 80 4", 0xffffff, LINE},
    {"type-elec", "O186 32 4", 0xffffff, LINE},
    {"type-elec", "O198 56 4", 0xffffff, LINE},
    {"type-elec", "O182 80 4", 0xffffff, LINE},
    {"type-metal", "M84 90V40l30-20h64l18 20v50z", 0xd4d9de, LINE},
    {"type-metal", "O140 58 18", 0xf1f3f5, LINE},
    {"type-metal", "O100 76 5", 0xf1f3f5, LINE},
    {"type-metal", "O180 76 5", 0xf1f3f5, LINE},
    {"type-metal", "O118 34 4", 0xf1f3f5, LINE},
    {"type-metal", "O166 34 4", 0xf1f3f5, LINE},
    {"type-print", "M70 12h140v84H70z", NONE, LINE},
    {"type-print", "M62 96h156v6H62z", 0xcfd4d9, LINE},
    {"type-print", "M70 30h140", NONE, LINE},
    {"type-print", "M128 24h24v16h-24z", 0x9aa2a9, LINE},
    {"type-print", "M136 40h8l-4 7z", 0x9aa2a9, LINE},
    {"type-print", "M112 72l28-12 28 12v20l-28 4-28-4z", 0x9cc3ee, LINE},
    {"type-print", "M112 72l28 8 28-8M140 80v16", NONE, LINE},
    {"type-wood", "M95 14h90v82H95z", 0xe5d8bf, LINE},
    {"type-wood", "M95 14h8v82h-8zM177 14h8v82h-8zM103 38h74v7h-74zM103 66h74v7h-74z", 0xcdb88f, LINE},
};

/** Makes a path of its text. Only for the text above: it knows no more letters than that has, and trusts it. */
QPainterPath pathOf(const char *text) {
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const auto number = [&text] {
        while (*text == ' ' || *text == ',')
            ++text;
        char *end = nullptr;
        const double value = std::strtod(text, &end);
        text = end;
        return value;
    };
    const auto point = [&](const QPointF &from) {
        const double x = number(), y = number();
        return from + QPointF(x, y);
    };
    char letter = 0;
    while (*text) {
        while (*text == ' ')
            ++text;
        if (std::isalpha(static_cast<unsigned char>(*text)))
            letter = *text++;
        const auto at = path.currentPosition();
        const QPointF from = std::islower(static_cast<unsigned char>(letter)) ? at : QPointF();
        switch (letter) {
        case 'M':
        case 'm':
            path.moveTo(point(from));
            letter = letter == 'M' ? 'L' : 'l'; // what further points mean
            break;
        case 'L':
        case 'l': path.lineTo(point(from)); break;
        case 'H': path.lineTo(number(), at.y()); break;
        case 'h': path.lineTo(at.x() + number(), at.y()); break;
        case 'V': path.lineTo(at.x(), number()); break;
        case 'v': path.lineTo(at.x(), at.y() + number()); break;
        case 'C':
        case 'c': {
            const auto first = point(from), second = point(from);
            path.cubicTo(first, second, point(from));
            break;
        }
        case 'O': {
            const auto centre = point({});
            const double radius = number();
            path.addEllipse(centre, radius, radius);
            break;
        }
        case 'R': {
            const auto corner = point({}), size = point({});
            const double radius = number();
            path.addRoundedRect(QRectF(corner, QSizeF(size.x(), size.y())), radius, radius);
            break;
        }
        case 'Z':
        case 'z': path.closeSubpath(); break;
        default: return path;
        }
        while (*text == ' ')
            ++text;
    }
    return path;
}

/** Draws a picture of drawPicture() at the size it is asked for, so it is never scaled from fewer pixels. */
class PictureEngine : public QIconEngine {
public:
    explicit PictureEngine(QString name) : m_name(std::move(name)) {}
    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override {
        painter->save();
        if (mode == QIcon::Disabled)
            painter->setOpacity(0.45);
        drawPicture(*painter, rect, m_name);
        painter->restore();
    }
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override { return scaledPixmap(size, mode, state, 1.0); }
    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal ratio) override {
        QPixmap pixmap(size * ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        paint(&painter, QRect(QPoint(), size), mode, state);
        return pixmap;
    }
    QIconEngine *clone() const override { return new PictureEngine(m_name); }
    QString key() const override { return QStringLiteral("hackcad-picture"); }

private:
    QString m_name;
};

} // namespace

void drawToolPicture(QPainter &painter, const QRectF &into, const QString &picture, const QString &name) {
    drawPicture(painter, into, picture);
    if (!picture.isEmpty() || name.isEmpty())
        return;
    painter.save();
    auto font = painter.font();
    font.setPixelSize(std::max(1, int(into.height() * 0.5)));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor(LINE));
    painter.drawText(into, Qt::AlignCenter, name.left(1).toUpper());
    painter.restore();
}

QIcon pictureIcon(const QString &name) { return QIcon(new PictureEngine(name)); }

void drawPicture(QPainter &painter, const QRectF &into, const QString &name) {
    const bool tool = name.startsWith(QLatin1String("tool-")), hole = name.startsWith(QLatin1String("hole-")), joint = name.startsWith(QLatin1String("joint-")), drawer = name.startsWith(QLatin1String("drawer-")), mate = name.startsWith(QLatin1String("mate-"));
    QSizeF sheet(112, 72);
    if (tool)
        sheet = QSizeF(56, 40);
    else if (hole)
        sheet = QSizeF(36, 24);
    else if (joint)
        sheet = QSizeF(106, 66);
    else if (drawer)
        sheet = QSizeF(96, 64);
    else if (mate)
        sheet = QSizeF(44, 32);
    else if (name.startsWith(QLatin1String("type-")))
        sheet = QSizeF(280, 110);
    else if (name.startsWith(QLatin1String("board-")) || name.startsWith(QLatin1String("proto-")))
        sheet = QSizeF(170, 84); // design/screens/DLG-ELEC-01/
    double width = 2;
    if (tool || joint || drawer)
        width = 1.3;
    else if (hole || mate)
        width = 1;
    const double scale = std::min(into.width() / sheet.width(), into.height() / sheet.height());
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(into, QColor(GROUND));
    painter.translate(into.center());
    painter.scale(scale, scale);
    painter.translate(-sheet.width() / 2, -sheet.height() / 2);
    for (const auto &shape : SHAPES) {
        if (name != QLatin1StringView(shape.picture))
            continue;
        painter.setPen(QPen(QColor(shape.line), width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(shape.fill == NONE ? QBrush(Qt::NoBrush) : QBrush(QColor(shape.fill)));
        painter.drawPath(pathOf(shape.path));
    }
    painter.restore();
}

Picture::Picture(QString name, QSize size, QWidget *parent) : QWidget(parent), m_name(std::move(name)), m_size(size) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(m_size.width() / 2));
        updateGeometry();
    });
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

QSize Picture::sizeHint() const { return scaled(m_size); }

void Picture::setName(const QString &name) {
    m_name = name;
    update();
}

void Picture::setImage(const QImage &image) {
    m_image = image;
    update();
}

void Picture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    if (m_image.isNull()) {
        drawPicture(painter, rect(), m_name);
        return;
    }
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QRect into(QPoint(), m_image.size().scaled(rect().size(), Qt::KeepAspectRatio));
    into.moveCenter(rect().center());
    painter.drawImage(into, m_image);
}
