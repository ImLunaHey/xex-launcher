#include "DesignSpec.hpp"

#include <cassert>
#include <iostream>

using namespace xexdashboard;

int main() {
    assert(design::kWidth == 1280);
    assert(design::kHeight == 720);
    assert(design::kSafeX == 67);
    assert(design::kTopbarHeight == 78);
    assert(design::kFooterY == 662);
    assert(design::kFooterHeight == 58);

    assert(design::kHeroEyebrowY == 124);
    assert(design::kHeroTitleY == 151);
    assert(design::kHeroDescriptionY == 235);
    assert(design::kHeroActionY == 286);
    assert(design::kHeroMetaY == 349);
    assert(design::kHeroArtX == 620);
    assert(design::kHeroArtY == 0);
    assert(design::kHeroArtWidth == 660);
    assert(design::kHeroArtHeight == 371);
    assert(design::kLibraryKickerY == 408);
    assert(design::kLibraryTitleY == 426);

    assert(design::kCardLayoutX == 67);
    assert(design::kSelectedCardY == 460);
    assert(design::kCardY == 474);
    assert(design::kCardWidth == 138);
    assert(design::kCardArtHeight == 119);
    assert(design::kCardHeight == 173);
    assert(design::kCardGap == 13);
    assert(design::kVisibleCards == 8);
    assert(design::kCardLayoutX - 4 == 63);
    assert(design::kCardLayoutX + design::kCardWidth + design::kCardGap == 218);
    assert(design::kCardLayoutX + design::kVisibleCards * design::kCardWidth +
           (design::kVisibleCards - 1) * design::kCardGap == 1262);

    assert(design::kPanelX == 840);
    assert(design::kPanelWidth == 440);
    assert(design::kPanelX + design::kPanelWidth == design::kWidth);
    assert(design::kPanelContentX == 879);
    assert(design::kPanelContentWidth == 362);
    assert(design::kPanelRowHeight == 58);

    std::cout << "xex-dashboard mockup parity constants passed\n";
    return 0;
}
