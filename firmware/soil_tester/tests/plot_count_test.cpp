#include "ui_navigation.h"
#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif
using D=JoystickDirection;
TEST_MAIN {
  UiNavigation ui(true,26,3);
  if(ui.page()!=UiPage::PlotCount || ui.draftCount()!=3 || ui.plotCount()!=3 || ui.confirmed() || ui.canMeasure())return 1;
  if(ui.choose()!=UiAction::SaveCount || ui.countConfirmed() || ui.page()!=UiPage::PlotCount)return 2;
  ui.navigate(D::Up);
  if(ui.draftCount()!=4 || ui.plotCount()!=3 || ui.canMeasure())return 3;
  // Persistence must be accepted explicitly; clicking the count never measures.
  if(!ui.confirmCount() || ui.page()!=UiPage::Plots || ui.plotCount()!=4 || !ui.countConfirmed() || ui.confirmed())return 4;
  ui.navigate(D::Up);
  if(ui.plotIndex()!=3 || ui.choose()!=UiAction::Redraw || !ui.canMeasure())return 5;
  if(ui.click()!=UiAction::Measure)return 6;
  ui.showResult();ui.navigate(D::Down);
  if(ui.resultTab()!=1 || !ui.navigate(D::Up) || ui.resultTab()!=0)return 7;
  // Decrease count after a result on D. Retry must not silently select A.
  ui.navigate(D::Left);ui.navigate(D::Left);ui.navigate(D::Left);
  if(ui.page()!=UiPage::PlotCount || ui.confirmed() || ui.canMeasure())return 8;
  for(int i=0;i<30;++i)ui.navigate(D::Down);
  if(ui.draftCount()!=1 || ui.plotCount()!=4 || ui.navigate(D::Down))return 9;
  if(!ui.confirmCount() || ui.plotIndex()!=0 || ui.plotCount()!=1)return 10;
  ui.choose();ui.navigate(D::Up);ui.choose();ui.choose();ui.choose();ui.choose();
  if(ui.page()!=UiPage::Plots || ui.confirmed() || ui.canMeasure())return 11;
  // Boot restores a count, but still requires count and plot confirmation.
  ui.restoreCount(7);
  if(ui.page()!=UiPage::PlotCount || ui.draftCount()!=7 || ui.countConfirmed() || ui.canMeasure())return 12;
  ui.restoreCount(0);if(ui.draftCount()!=7)return 13;
  ui.restoreCount(255);if(ui.draftCount()!=7)return 14;
  for(int i=0;i<40;++i)ui.navigate(D::Up);
  if(ui.draftCount()!=26 || ui.navigate(D::Up) || ui.navigate(D::Left))return 15;
  // An info round-trip cannot bypass setup.
  if(ui.choose()!=UiAction::SaveCount || ui.click()!=UiAction::None)return 20;
  if(ui.page()!=UiPage::PlotCount || ui.canMeasure())return 16;
  ui.confirmCount();ui.choose();ui.selectFull(false);ui.showResult();
  if(ui.navigate(D::Down) || ui.resultTab()!=0)return 17;
  UiNavigation empty(true,0,0);
  if(empty.confirmCount() || empty.click()!=UiAction::None || empty.canMeasure())return 18;
  UiNavigation custom(true,32,5);
  if(custom.draftCount()!=5 || custom.capacity()!=32)return 19;
  return 0;
}
