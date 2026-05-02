// Copyright (C) 2016-2018  Luca Weiss <luca (at) z3ntu (dot) xyz>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "device_p.h"
#include "libopenrazer.h"
#include "libopenrazer_private.h"

#include <QVector>

namespace libopenrazer {

namespace razer_test {

Device::Device(QDBusObjectPath objectPath)
{
    d = new DevicePrivate();
    d->mParent = this;
    d->mObjectPath = objectPath;
    d->supportedFx = d->getSupportedFx();
    d->supportedFeatures = d->getSupportedFeatures();

    for (const QDBusObjectPath &ledPath : d->getLedObjectPaths()) {
        Led *led = new Led(this, ledPath);
        d->leds.append(led);
    }
}

Device::~Device()
{
    for (libopenrazer::Led *led : d->leds) {
        delete led;
    }
}

QDBusObjectPath Device::objectPath()
{
    return d->mObjectPath;
}

bool Device::hasFeature(const QString &featureStr)
{
    return d->supportedFeatures.contains(featureStr);
}

QString Device::getDeviceImageUrl()
{
    return ""; // TODO Needs implementation
}

QList<QDBusObjectPath> DevicePrivate::getLedObjectPaths()
{
    QVariant reply = deviceIface()->property("Leds");
    return handleDBusVariant<QList<QDBusObjectPath>>(reply, deviceIface()->lastError(), Q_FUNC_INFO);
}

QList<::libopenrazer::Led *> Device::getLeds()
{
    return d->leds;
}

QStringList DevicePrivate::getSupportedFx()
{
    QVariant reply = deviceIface()->property("SupportedFx");
    return handleDBusVariant<QStringList>(reply, deviceIface()->lastError(), Q_FUNC_INFO);
}

QStringList DevicePrivate::getSupportedFeatures()
{
    QVariant reply = deviceIface()->property("SupportedFeatures");
    return handleDBusVariant<QStringList>(reply, deviceIface()->lastError(), Q_FUNC_INFO);
}

QString Device::getDeviceMode()
{
    return "error"; // TODO Needs implementation
}

QString Device::getSerial()
{
    QDBusReply<QString> reply = d->deviceIface()->call("getSerial");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getDeviceName()
{
    QVariant reply = d->deviceIface()->property("Name");
    return handleDBusVariant<QString>(reply, d->deviceIface()->lastError(), Q_FUNC_INFO);
}

QString Device::getDeviceType()
{
    QVariant reply = d->deviceIface()->property("Type");
    return handleDBusVariant<QString>(reply, d->deviceIface()->lastError(), Q_FUNC_INFO);
}

QString Device::getFirmwareVersion()
{
    QDBusReply<QString> reply = d->deviceIface()->call("getFirmwareVersion");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getKeyboardLayout()
{
    QDBusReply<QString> reply = d->deviceIface()->call("getKeyboardLayout");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

ushort Device::getPollRate()
{
    QDBusReply<ushort> reply = d->deviceIface()->call("getPollRate");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setPollRate(ushort pollrate)
{
    QDBusReply<bool> reply = d->deviceIface()->call("setPollRate", QVariant::fromValue(pollrate));
    handleVoidDBusReply(reply, Q_FUNC_INFO);
}

QVector<ushort> Device::getSupportedPollRates()
{
    // TODO Needs implementation
    return { 125, 500, 1000 };
}

void Device::setDPI(::openrazer::DPI dpi)
{
    QDBusReply<bool> reply = d->deviceIface()->call("setDPI", QVariant::fromValue(dpi));
    handleVoidDBusReply(reply, Q_FUNC_INFO);
}

::openrazer::DPI Device::getDPI()
{
    QDBusReply<::openrazer::DPI> reply = d->deviceIface()->call("getDPI");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setDPIStages(uchar activeStage, QVector<::openrazer::DPI> dpiStages)
{
    // TODO Needs implementation
}

QPair<uchar, QVector<::openrazer::DPI>> Device::getDPIStages()
{
    // TODO Needs implementation
    return { 0, {} };
}

ushort Device::maxDPI()
{
    QDBusReply<ushort> reply = d->deviceIface()->call("getMaxDPI");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QVector<ushort> Device::getAllowedDPI()
{
    // TODO Needs implementation
    return {};
}

double Device::getBatteryPercent()
{
    // TODO Needs implementation
    return 100;
}

bool Device::isCharging()
{
    // TODO Needs implementation
    return true;
}

ushort Device::getIdleTime()
{
    // TODO Needs implementation
    return 900;
}

void Device::setIdleTime(ushort idleTime)
{
    // TODO Needs implementation
}

double Device::getLowBatteryThreshold()
{
    // TODO Needs implementation
    return 15;
}

void Device::setLowBatteryThreshold(double threshold)
{
    // TODO Needs implementation
}

void Device::displayCustomFrame()
{
    QDBusReply<bool> reply = d->deviceIface()->call("displayCustomFrame");
    handleVoidDBusReply(reply, Q_FUNC_INFO);
}

void Device::defineCustomFrame(uchar row, uchar startColumn, uchar endColumn, QVector<::openrazer::RGB> colorData)
{
    QDBusReply<bool> reply = d->deviceIface()->call("defineCustomFrame", QVariant::fromValue(row), QVariant::fromValue(startColumn), QVariant::fromValue(endColumn), QVariant::fromValue(colorData));
    handleVoidDBusReply(reply, Q_FUNC_INFO);
}

::openrazer::MatrixDimensions Device::getMatrixDimensions()
{
    QVariant reply = d->deviceIface()->property("MatrixDimensions");
    return handleDBusVariant<::openrazer::MatrixDimensions>(reply, d->deviceIface()->lastError(), Q_FUNC_INFO);
}

// ---- Headset / audio device methods ----
//
// The razer_test backend doesn't model headset features. These stubs raise an
// exception so callers see a clear error if they attempt them without first
// checking hasFeature() — which will always return false in this backend.

static inline void notImplementedAudio(const char *func)
{
    throw DBusException("Not implemented in razer_test backend",
                        QString::fromLatin1(func) + " is not available in the razer_test backend; check hasFeature() first.");
}

double Device::getMicVolume()
{
    notImplementedAudio(Q_FUNC_INFO);
    return 0.0;
}

void Device::setMicVolume(double)
{
    notImplementedAudio(Q_FUNC_INFO);
}

int Device::getWirelessPowerSave()
{
    notImplementedAudio(Q_FUNC_INFO);
    return 0;
}

void Device::setWirelessPowerSave(int)
{
    notImplementedAudio(Q_FUNC_INFO);
}

bool Device::getUltraLowLatency()
{
    notImplementedAudio(Q_FUNC_INFO);
    return false;
}

void Device::setUltraLowLatency(bool)
{
    notImplementedAudio(Q_FUNC_INFO);
}

QVector<int> Device::getHeadphoneEq()
{
    notImplementedAudio(Q_FUNC_INFO);
    return {};
}

void Device::setHeadphoneEq(QVector<int>)
{
    notImplementedAudio(Q_FUNC_INFO);
}

bool Device::getThxSpatialAudio()
{
    notImplementedAudio(Q_FUNC_INFO);
    return false;
}

void Device::setThxSpatialAudio(bool)
{
    notImplementedAudio(Q_FUNC_INFO);
}

int Device::getSidetone() { notImplementedAudio(Q_FUNC_INFO); return 0; }
void Device::setSidetone(int) { notImplementedAudio(Q_FUNC_INFO); }
QVector<int> Device::getMicEq() { notImplementedAudio(Q_FUNC_INFO); return {}; }
void Device::setMicEq(QVector<int>) { notImplementedAudio(Q_FUNC_INFO); }
int Device::getMicEqPreset() { notImplementedAudio(Q_FUNC_INFO); return 0; }
void Device::setMicEqPreset(int) { notImplementedAudio(Q_FUNC_INFO); }
int Device::getAudioFunctionButton() { notImplementedAudio(Q_FUNC_INFO); return 1; }
void Device::setAudioFunctionButton(int) { notImplementedAudio(Q_FUNC_INFO); }
int Device::getGameChatBalance() { notImplementedAudio(Q_FUNC_INFO); return 10; }
void Device::setGameChatBalance(int) { notImplementedAudio(Q_FUNC_INFO); }
int Device::getInCallAudioMix() { notImplementedAudio(Q_FUNC_INFO); return 0; }
void Device::setInCallAudioMix(int) { notImplementedAudio(Q_FUNC_INFO); }
bool Device::getAudioPrompts() { notImplementedAudio(Q_FUNC_INFO); return true; }
void Device::setAudioPrompts(bool) { notImplementedAudio(Q_FUNC_INFO); }
QPair<int, int> Device::getAnc() { notImplementedAudio(Q_FUNC_INFO); return { 0, 1 }; }
void Device::setAnc(int, int) { notImplementedAudio(Q_FUNC_INFO); }

QDBusInterface *DevicePrivate::deviceIface()
{
    if (iface == nullptr) {
        iface = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "io.github.openrazer1.Device",
                                   OPENRAZER_DBUS_BUS, mParent);
    }
    if (!iface->isValid()) {
        fprintf(stderr, "%s\n",
                qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return iface;
}

}

}
