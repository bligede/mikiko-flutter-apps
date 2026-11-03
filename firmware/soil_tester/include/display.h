#pragma once

#include "measurement_record.h"
#include "ui_navigation.h"
#include "robot_animation.h"

// Rendering only: no fabricated readings, sensor transactions, or cloud writes.
namespace display {
void begin();
void invalidate();
void robotFace(const RobotPose& pose);
void battery(const BatteryReading& reading);
void plotCount(uint8_t draft,uint8_t maximum);
void plots(uint8_t selected,uint8_t count=::plots::kDefaultCount,const PlotDefinition* items=::plots::kItems);
void cloudConnection(const char* status,const char* code,bool wifi,bool paired);
void gardens(const char* name,const char* location,uint8_t selected,uint8_t count,const char* status);
void cloudContext(const char* farmName,const char* status,uint8_t pending);
void cloudQueue(const char* status,uint8_t total,uint8_t legacy);
void ready(const PlotDefinition& plot, bool full, uint8_t focus);
void info(int centerXMv, int centerYMv);
void measuring(const MeasurementRecord& record, uint8_t attempt);
void reading(const MeasurementRecord& record, uint8_t tab, bool acknowledged, bool durable,bool cloudConfirmed=false);
void emptyResult(uint8_t focus);
void resultMenu(const MeasurementRecord& record,uint8_t focus);
void deviceMenu(uint8_t focus);
void error(const MeasurementRecord& record, uint8_t code, uint8_t focus);
void sync(uint8_t count, bool waiting, bool storageOk, bool acknowledged,
          bool timedOut,const MeasurementRecord* record,uint8_t focus=0);
void batteryDetail();
void notice(const char* title, const char* detail);
}  // namespace display
