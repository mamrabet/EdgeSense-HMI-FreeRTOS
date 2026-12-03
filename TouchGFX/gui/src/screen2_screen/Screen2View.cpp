#include <gui/screen2_screen/Screen2View.hpp>

Screen2View::Screen2View()
{

}

void Screen2View::setupScreen()
{
    Screen2ViewBase::setupScreen();
}

void Screen2View::tearDownScreen()
{
    Screen2ViewBase::tearDownScreen();
}

void Screen2View::updateRtosHealth(RtosHealth_t health){
    Unicode::snprintfFloat(freeheapBuffer, FREEHEAP_SIZE, "%.1f", (unsigned int)health.free_heap / 1024.0f);
    freeheap.invalidate();

    Unicode::snprintfFloat(minheapBuffer, MINHEAP_SIZE, "%.1f", (unsigned int)health.min_heap / 1024.0f);
    minheap.invalidate();

    Unicode::snprintf(sensorstackBuffer, SENSORSTACK_SIZE, "%u", (unsigned int)health.sensor_stack_hwm);
    sensorstack.invalidate();

    Unicode::snprintf(alarmstackBuffer, ALARMSTACK_SIZE, "%u", (unsigned int)health.alarm_stack_hwm);
    alarmstack.invalidate();

    Unicode::snprintf(uptimeBuffer, UPTIME_SIZE, "%u", (unsigned int)health.uptime_sec);
    uptime.invalidate();

    Unicode::snprintf(cpuBuffer, CPU_SIZE, "%u",  (unsigned int)health.cpu_load_pct);
    cpu.invalidate();

    Unicode::fromUTF8((const uint8_t *)health.last_log, logTextBuffer, LOGTEXT_SIZE);
    logText.invalidate();
}
