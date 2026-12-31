/**
 * @file
 * The question what to do about a rule of a sketch that cannot hold beside the others.
 */
#pragma once

#include "clash_card.h"

/** The card of the open sketch, DLG-SKETCH-03; SketchClash fills it and does what is chosen. */
class SketchClashCard : public ClashCard {
    Q_OBJECT
public:
    using ClashCard::ClashCard;
};
