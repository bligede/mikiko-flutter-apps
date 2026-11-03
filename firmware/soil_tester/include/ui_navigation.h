#pragma once
#include "debounced_joystick.h"

enum class UiPage : uint8_t { PlotCount, Plots, Ready, Result, ResultMenu, DeviceMenu, Error, Sync, Info, Battery };
enum class UiAction : uint8_t { None, Redraw, Measure, Export, SaveCount };

class UiNavigation {
 public:
  UiNavigation(bool full,uint8_t capacity,uint8_t initial=255)
      : full_(full),capacity_(capacity),count_(initial>=1 && initial<=capacity?initial:capacity),draft_(count_) {
    if(!capacity_) page_=UiPage::Plots;
  }
  UiPage page() const { return page_; }
  bool full() const { return full_; }
  uint8_t plotIndex() const { return selected_; }
  uint8_t focus() const { return focus_; }
  uint8_t plotCount() const { return count_; }
  uint8_t draftCount() const { return draft_; }
  uint8_t capacity() const { return capacity_; }
  bool countConfirmed() const { return countConfirmed_; }
  uint8_t resultTab() const { return resultTab_; }
  bool confirmed() const { return countConfirmed_ && confirmed_ && selected_<count_; }
  void restoreCount(uint8_t saved) {
    if(saved>=1 && saved<=capacity_) count_=saved;
    draft_=count_;countConfirmed_=false;confirmed_=false;
    page_=capacity_?UiPage::PlotCount:UiPage::Plots;focus_=0;
  }
  bool confirmCount() {
    if(page_!=UiPage::PlotCount || !draft_ || draft_>capacity_) return false;
    count_=draft_;countConfirmed_=true;confirmed_=false;
    if(selected_>=count_) selected_=0;
    page_=UiPage::Plots;focus_=0;return true;
  }
  void editCount() {
    draft_=count_;confirmed_=false;countConfirmed_=false;
    page_=capacity_?UiPage::PlotCount:UiPage::Plots;focus_=0;
  }
  void selectFull(bool full) { full_=full; }
  void setSending(bool sending) { sending_=sending; }
  void resultAvailable(uint8_t plot,bool full) {
    hasResult_=true;resultPlot_=plot;resultFull_=full;
  }
  void showResult() {
    resultAvailable(selected_,full_);page_=UiPage::Result;focus_=0;resultTab_=0;resultReturnPage_=UiPage::Ready;
  }
  void showError() {
    hasResult_=false;resultPlot_=selected_;resultFull_=full_;page_=UiPage::Error;focus_=0;
  }
  void choosePlot() { page_=countConfirmed_?UiPage::Plots:capacity_?UiPage::PlotCount:UiPage::Plots;focus_=0;confirmed_=false; }
  bool canMeasure() const {
    return page_==UiPage::Ready && confirmed();
  }
  // Physical SW is exclusively for measurement; right chooses menu entries.
  UiAction click() { return canMeasure()?UiAction::Measure:UiAction::None; }
  UiAction choose() {
    switch(page_) {
      case UiPage::PlotCount: return capacity_?UiAction::SaveCount:UiAction::None;
      case UiPage::Plots:
        if(!count_ || !countConfirmed_) return UiAction::None;
        confirmed_=true;page_=UiPage::Ready;focus_=0;break;
      case UiPage::Ready:
        if(focus_<2) full_=focus_==0;
        else {page_=UiPage::DeviceMenu;focus_=hasResult_?0:1;}
        break;
      case UiPage::Result:
        if(hasResult_) { page_=UiPage::ResultMenu;focus_=0; }
        else choosePlot();
        break;
      case UiPage::ResultMenu:
        if(focus_==0) readyForResult();
        else if(focus_==1) choosePlot();
        else {syncReturnPage_=UiPage::ResultMenu;syncReturnFocus_=2;page_=UiPage::Sync;focus_=0;}
        break;
      case UiPage::DeviceMenu:
        if(focus_==0) {resultReturnPage_=UiPage::DeviceMenu;page_=UiPage::Result;focus_=0;}
        else if(focus_==1) {syncReturnPage_=UiPage::DeviceMenu;syncReturnFocus_=1;page_=UiPage::Sync;focus_=0;}
        else {returnPage_=UiPage::DeviceMenu;returnFocus_=2;page_=UiPage::Info;focus_=0;}
        break;
      case UiPage::Error:
        if(focus_==0) readyForResult();else choosePlot();
        break;
      case UiPage::Sync:
        if(focus_==0)return sending_?UiAction::None:UiAction::Export;
        returnPage_=UiPage::Sync;returnFocus_=1;page_=UiPage::Info;focus_=0;break;
      case UiPage::Info: page_=UiPage::Battery;break;
      case UiPage::Battery: return UiAction::None;
    }
    return UiAction::Redraw;
  }
  bool navigate(JoystickDirection d) {
    if(d==JoystickDirection::None || d==JoystickDirection::Right) return false;
    if(page_==UiPage::Battery) {
      if(d!=JoystickDirection::Left) return false;
      page_=UiPage::Info;return true;
    }
    if(page_==UiPage::Info) {
      if(d!=JoystickDirection::Left) return false;
      page_=returnPage_;focus_=returnFocus_;return true;
    }
    if(d==JoystickDirection::Left) {
      switch(page_) {
        case UiPage::Plots: if(!capacity_) return false;editCount();break;
        case UiPage::Ready: choosePlot();break;
        case UiPage::Result:
          if(resultReturnPage_==UiPage::DeviceMenu) {page_=UiPage::DeviceMenu;focus_=0;}
          else if(hasResult_)readyForResult();else choosePlot();
          break;
        case UiPage::ResultMenu: page_=UiPage::Result;focus_=0;break;
        case UiPage::DeviceMenu: page_=UiPage::Ready;focus_=2;break;
        case UiPage::Error: readyForResult();break;
        case UiPage::Sync: page_=syncReturnPage_;focus_=syncReturnFocus_;break;
        default: return false;
      }
      return true;
    }
    const int delta=d==JoystickDirection::Down?1:-1;
    if(page_==UiPage::PlotCount) {
      if(!capacity_) return false;
      const int next=static_cast<int>(draft_)-delta;
      if(next<1 || next>capacity_) return false;
      draft_=static_cast<uint8_t>(next);
    } else if(page_==UiPage::Plots) {
      if(!count_) return false;
      selected_=static_cast<uint8_t>((selected_+count_+delta)%count_);confirmed_=false;
    } else if(page_==UiPage::Ready || page_==UiPage::DeviceMenu || page_==UiPage::ResultMenu) focus_=(focus_+3+delta)%3;
    else if(page_==UiPage::Sync)focus_=1-focus_;
    else if(page_==UiPage::Result && hasResult_) {
      if(!resultFull_) return false;
      resultTab_=1-resultTab_;
    }
    else if(page_==UiPage::Error || (page_==UiPage::Result && !hasResult_)) focus_=1-focus_;
    else return false;
    return true;
  }
 private:
  void readyForResult() {
    if(!countConfirmed_ || resultPlot_>=count_) { choosePlot();return; }
    selected_=resultPlot_;full_=resultFull_;confirmed_=true;page_=UiPage::Ready;focus_=0;
  }
  UiPage page_=UiPage::PlotCount,returnPage_=UiPage::PlotCount;
  UiPage resultReturnPage_=UiPage::Ready,syncReturnPage_=UiPage::ResultMenu;
  uint8_t returnFocus_=0,syncReturnFocus_=2;
  bool full_;
  uint8_t capacity_,count_,draft_,selected_=0,focus_=0,resultPlot_=255,resultTab_=0;
  bool countConfirmed_=false;
  bool confirmed_=false,hasResult_=false,resultFull_=true,sending_=false;
};
