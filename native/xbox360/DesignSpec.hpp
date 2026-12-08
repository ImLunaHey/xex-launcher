#ifndef XEX_DASHBOARD_DESIGN_SPEC_HPP
#define XEX_DASHBOARD_DESIGN_SPEC_HPP

// Canonical 1280x720 geometry measured from the accepted browser mockup.
// The native renderer consumes these values directly so the two surfaces do
// not drift through independent visual tuning.
namespace xexdashboard {
namespace design {

const int kWidth = 1280;
const int kHeight = 720;
const int kSafeX = 67;
const int kTopbarHeight = 78;
const int kFooterY = 662;
const int kFooterHeight = 58;

const int kHeroEyebrowY = 124;
const int kHeroTitleY = 151;
const int kHeroDescriptionY = 235;
const int kHeroActionY = 286;
const int kHeroMetaY = 349;
const int kHeroArtX = 620;
const int kHeroArtY = 0;
const int kHeroArtWidth = 660;
const int kHeroArtHeight = 371;
const int kHeroArtNumberX = 1008;
const int kHeroArtNumberY = 174;

const int kLibraryKickerY = 408;
const int kLibraryTitleY = 426;
const int kCardLayoutX = 67;
const int kCardY = 474;
const int kSelectedCardY = 460;
const int kCardWidth = 138;
const int kCardHeight = 173;
const int kCardArtHeight = 119;
const int kCardGap = 13;
const int kVisibleCards = 8;

const int kPanelX = 840;
const int kPanelWidth = 440;
const int kPanelPadding = 39;
const int kPanelContentX = 879;
const int kPanelContentWidth = 362;
const int kPanelEyebrowY = 36;
const int kPanelTitleY = 60;
const int kPanelCloseX = 1204;
const int kPanelCloseY = 36;
const int kPanelRowHeight = 58;

} // namespace design
} // namespace xexdashboard

#endif
