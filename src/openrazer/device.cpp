// Copyright (C) 2016-2018  Luca Weiss <luca (at) z3ntu (dot) xyz>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "device_p.h"
#include "libopenrazer.h"
#include "libopenrazer_private.h"

#include <QDBusReply>
#include <QDomDocument>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVector>

namespace libopenrazer {

namespace openrazer {

Device::Device(QDBusObjectPath objectPath)
{
    d = new DevicePrivate();
    d->mParent = this;
    d->mObjectPath = objectPath;

    d->introspect();
    d->setupCapabilities();

    QMap<::openrazer::LedId, QString>::const_iterator i = d->supportedLeds.constBegin();
    while (i != d->supportedLeds.constEnd()) {
        Led *led = new Led(this, d->mObjectPath, i.key(), i.value());
        d->leds.append(led);
        ++i;
    }
}

Device::~Device()
{
    for (libopenrazer::Led *led : d->leds) {
        delete led;
    }
}

void DevicePrivate::introspect()
{
    QStringList intr;

    QDBusMessage m = QDBusMessage::createMethodCall(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "org.freedesktop.DBus.Introspectable", "Introspect");
    QDBusReply<QString> reply = OPENRAZER_DBUS_BUS.call(m);
    if (!reply.isValid()) {
        throw DBusException(reply.error());
    }
    QDomDocument doc;
    doc.setContent(reply.value());

    QDomNodeList nodes = doc.documentElement().childNodes();
    for (int i = 0; i < nodes.count(); i++) {
        // Check if "interface" and also not org.freedesktop.DBus.Introspectable
        QDomElement element = nodes.at(i).toElement();
        QString interfacename = element.attributeNode("name").value();

        QDomNodeList methodnodes = element.childNodes();
        for (int ii = 0; ii < methodnodes.count(); ii++) {
            QDomElement methodelement = methodnodes.at(ii).toElement();
            intr.append(interfacename + ";" + methodelement.attributeNode("name").value());
        }
        intr.append(interfacename);
    }
    introspection = intr;
}

/**
 * Fill "capabilities" list with the capabilities of the device. Names are from the pylib, parsed with the script ./scripts/capabilities_to_cpp.sh in the root of this repo.
 */
void DevicePrivate::setupCapabilities()
{
    if (hasCapabilityInternal("razer.device.misc", "getKeyboardLayout"))
        supportedFeatures.append("keyboard_layout");
    if (hasCapabilityInternal("razer.device.dpi", "setDPI"))
        supportedFeatures.append("dpi");
    if (hasCapabilityInternal("razer.device.dpi", "availableDPI"))
        supportedFeatures.append("restricted_dpi");
    if (hasCapabilityInternal("razer.device.dpi", "setDPIStages"))
        supportedFeatures.append("dpi_stages");
    if (hasCapabilityInternal("razer.device.misc", "setPollRate"))
        supportedFeatures.append("poll_rate");
    if (hasCapabilityInternal("razer.device.lighting.chroma", "setCustom"))
        supportedFeatures.append("custom_frame");
    if (hasCapabilityInternal("razer.device.power", "getBattery"))
        supportedFeatures.append("battery");
    if (hasCapabilityInternal("razer.device.power", "getLowBatteryThreshold"))
        supportedFeatures.append("low_battery_threshold");
    if (hasCapabilityInternal("razer.device.power", "getIdleTime"))
        supportedFeatures.append("idle_time");
    if (hasCapabilityInternal("razer.device.audio.microphone", "setVolume"))
        supportedFeatures.append("audio_microphone");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setWirelessPowerSave"))
        supportedFeatures.append("audio_wireless_power_save");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setUltraLowLatency"))
        supportedFeatures.append("audio_ultra_low_latency");
    if (hasCapabilityInternal("razer.device.audio.equalizer", "setHeadphoneEQ"))
        supportedFeatures.append("audio_headphone_eq");
    if (hasCapabilityInternal("razer.device.audio.effects", "setThxSpatialAudio"))
        supportedFeatures.append("audio_thx_spatial");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setSidetone"))
        supportedFeatures.append("audio_sidetone");
    if (hasCapabilityInternal("razer.device.audio.equalizer", "setMicEQ"))
        supportedFeatures.append("audio_mic_eq");
    if (hasCapabilityInternal("razer.device.audio.equalizer", "setMicEQPreset"))
        supportedFeatures.append("audio_mic_eq_preset");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setAudioFunctionButton"))
        supportedFeatures.append("audio_function_button");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setGameChatBalance"))
        supportedFeatures.append("audio_game_chat_balance");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setInCallAudioMix"))
        supportedFeatures.append("audio_in_call_audio_mix");
    if (hasCapabilityInternal("razer.device.audio.headphone", "setAudioPrompts"))
        supportedFeatures.append("audio_prompts");
    if (hasCapabilityInternal("razer.device.audio.effects", "setAnc"))
        supportedFeatures.append("audio_anc");

    // razer.device.lighting.chroma more than only the normal fx, so check for methods directly
    if (hasCapabilityInternal("razer.device.lighting.chroma", "setNone")
        || hasCapabilityInternal("razer.device.lighting.chroma", "setStatic")
        || hasCapabilityInternal("razer.device.lighting.bw2013")
        || hasCapabilityInternal("razer.device.lighting.brightness"))
        supportedLeds.insert(::openrazer::LedId::Unspecified, "Chroma");
    if (hasCapabilityInternal("razer.device.lighting.logo"))
        supportedLeds.insert(::openrazer::LedId::LogoLED, "Logo");
    if (hasCapabilityInternal("razer.device.lighting.scroll"))
        supportedLeds.insert(::openrazer::LedId::ScrollWheelLED, "Scroll");
    if (hasCapabilityInternal("razer.device.lighting.backlight"))
        supportedLeds.insert(::openrazer::LedId::BacklightLED, "Backlight");
    if (hasCapabilityInternal("razer.device.lighting.left"))
        supportedLeds.insert(::openrazer::LedId::LeftSideLED, "Left");
    if (hasCapabilityInternal("razer.device.lighting.right"))
        supportedLeds.insert(::openrazer::LedId::RightSideLED, "Right");
    if (hasCapabilityInternal("razer.device.lighting.profile_led", "setRedLED"))
        supportedLeds.insert(::openrazer::LedId::KeymapRedLED, "RedLED");
    if (hasCapabilityInternal("razer.device.lighting.profile_led", "setGreenLED"))
        supportedLeds.insert(::openrazer::LedId::KeymapGreenLED, "GreenLED");
    if (hasCapabilityInternal("razer.device.lighting.profile_led", "setBlueLED"))
        supportedLeds.insert(::openrazer::LedId::KeymapBlueLED, "BlueLED");
    if (hasCapabilityInternal("razer.device.lighting.charging"))
        supportedLeds.insert(::openrazer::LedId::ChargingLED, "Charging");
    if (hasCapabilityInternal("razer.device.lighting.fast_charging"))
        supportedLeds.insert(::openrazer::LedId::FastChargingLED, "FastCharging");
    if (hasCapabilityInternal("razer.device.lighting.fully_charged"))
        supportedLeds.insert(::openrazer::LedId::FullyChargedLED, "FullyCharged");
}

/**
 * Internal method to determine whether a device has a given capability based on interface and method names.
 */
bool DevicePrivate::hasCapabilityInternal(const QString &interface, const QString &method)
{
    if (method.isNull()) {
        return introspection.contains(interface);
    }
    return introspection.contains(interface + ";" + method);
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
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getRazerUrls");
    QString json = handleDBusReply(reply, Q_FUNC_INFO);
    return QJsonDocument::fromJson(json.toUtf8()).object().value("top_img").toString();
}

// ----- DBUS METHODS -----

QList<::libopenrazer::Led *> Device::getLeds()
{
    return d->leds;
}

QString Device::getDeviceMode()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getDeviceMode");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getSerial()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getSerial");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getDeviceName()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getDeviceName");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getDeviceType()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getDeviceType");
    QString type = handleDBusReply(reply, Q_FUNC_INFO);
    const QHash<QString, QString> translationTable = {
        { "core", "accessory" },
        { "mousemat", "mousepad" },
        { "mug", "accessory" },
    };
    if (translationTable.contains(type))
        return translationTable.value(type);
    return type;
}

QString Device::getFirmwareVersion()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getFirmware");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QString Device::getKeyboardLayout()
{
    QDBusReply<QString> reply = d->deviceMiscIface()->call("getKeyboardLayout");
    QString layout = handleDBusReply(reply, Q_FUNC_INFO);
    const QHash<QString, QString> translationTable = {
        { "de_DE", "German" },
        { "el_GR", "Greek" },
        { "en_GB", "UK" },
        { "en_US", "US" },
        { "en_US_mac", "US-mac" },
        { "es_ES", "Spanish" },
        { "fr_FR", "French" },
        { "it_IT", "Italian" },
        { "ja_JP", "Japanese" },
        { "pt_PT", "Portuguese" },
    };
    if (translationTable.contains(layout))
        return translationTable.value(layout);
    return layout;
}

ushort Device::getPollRate()
{
    QDBusReply<int> reply = d->deviceMiscIface()->call("getPollRate");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setPollRate(ushort pollrate)
{
    QDBusReply<void> reply = d->deviceMiscIface()->call("setPollRate", QVariant::fromValue(pollrate));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QVector<ushort> Device::getSupportedPollRates()
{
    // Not every device has getSupportedPollRates yet, return defaults in that case.
    if (!d->hasCapabilityInternal("razer.device.misc", "getSupportedPollRates")) {
        return { 125, 500, 1000 };
    }
    QDBusReply<QVector<ushort>> reply = d->deviceMiscIface()->call("getSupportedPollRates");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setDPI(::openrazer::DPI dpi)
{
    QDBusReply<void> reply = d->deviceDpiIface()->call("setDPI", QVariant::fromValue(dpi.dpi_x), QVariant::fromValue(dpi.dpi_y));
    handleDBusReply(reply, Q_FUNC_INFO);
}

::openrazer::DPI Device::getDPI()
{
    QDBusReply<QList<int>> reply = d->deviceDpiIface()->call("getDPI");
    QList<int> dpi = handleDBusReply(reply, Q_FUNC_INFO);
    if (dpi.size() == 1) {
        return { static_cast<ushort>(dpi[0]), 0 };
    } else if (dpi.size() == 2) {
        return { static_cast<ushort>(dpi[0]), static_cast<ushort>(dpi[1]) };
    } else {
        throw DBusException("Invalid return array from DPI", "The DPI return array has an invalid size.");
    }
}

void Device::setDPIStages(uchar activeStage, QVector<::openrazer::DPI> dpiStages)
{
    QDBusReply<void> reply = d->deviceDpiIface()->call("setDPIStages", QVariant::fromValue(activeStage), QVariant::fromValue(dpiStages));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QPair<uchar, QVector<::openrazer::DPI>> Device::getDPIStages()
{
    QDBusReply<QPair<uchar, QVector<::openrazer::DPI>>> reply = d->deviceDpiIface()->call("getDPIStages");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

ushort Device::maxDPI()
{
    QDBusReply<int> reply = d->deviceDpiIface()->call("maxDPI");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

double Device::getBatteryPercent()
{
    QDBusReply<double> reply = d->devicePowerIface()->call("getBattery");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

bool Device::isCharging()
{
    QDBusReply<bool> reply = d->devicePowerIface()->call("isCharging");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

QVector<ushort> Device::getAllowedDPI()
{
    QDBusReply<QVector<int>> reply = d->deviceDpiIface()->call("availableDPI");
    QVector<int> values = handleDBusReply(reply, Q_FUNC_INFO);
    if (values.isEmpty())
        throw DBusException("Invalid return array from availableDPI", "The availableDPI return array is empty.");
    // Convert QVector<int> to QVector<ushort>
    QVector<ushort> out;
    out.reserve(values.size());
    std::transform(values.cbegin(), values.cend(), std::back_inserter(out),
                   [](int c) { return static_cast<ushort>(c); });
    return out;
}

ushort Device::getIdleTime()
{
    QDBusReply<ushort> reply = d->devicePowerIface()->call("getIdleTime");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setIdleTime(ushort idleTime)
{
    QDBusReply<void> reply = d->devicePowerIface()->call("setIdleTime", QVariant::fromValue(idleTime));
    handleDBusReply(reply, Q_FUNC_INFO);
}

double Device::getLowBatteryThreshold()
{
    QDBusReply<uchar> reply = d->devicePowerIface()->call("getLowBatteryThreshold");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setLowBatteryThreshold(double threshold)
{
    QDBusReply<void> reply = d->devicePowerIface()->call("setLowBatteryThreshold", QVariant::fromValue(threshold));
    handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::displayCustomFrame()
{
    QDBusReply<void> reply = d->deviceLightingChromaIface()->call("setCustom");
    handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::defineCustomFrame(uchar row, uchar startColumn, uchar endColumn, QVector<::openrazer::RGB> colorData)
{
    QByteArray data;
    data.append(row);
    data.append(startColumn);
    data.append(endColumn);
    for (const ::openrazer::RGB &color : colorData) {
        data.append(color.r);
        data.append(color.g);
        data.append(color.b);
    }
    QDBusReply<void> reply = d->deviceLightingChromaIface()->call("setKeyRow", data);
    handleDBusReply(reply, Q_FUNC_INFO);
}

::openrazer::MatrixDimensions Device::getMatrixDimensions()
{
    QDBusReply<QList<int>> reply = d->deviceMiscIface()->call("getMatrixDimensions");
    QList<int> dims = handleDBusReply(reply, Q_FUNC_INFO);
    if (dims.size() != 2)
        throw DBusException("Invalid return array from getMatrixDimensions", "The getMatrixDimensions return array has an invalid size.");
    return { static_cast<uchar>(dims[0]), static_cast<uchar>(dims[1]) };
}

double Device::getMicVolume()
{
    QDBusReply<double> reply = d->deviceAudioMicrophoneIface()->call("getVolume");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setMicVolume(double volume)
{
    QDBusReply<void> reply = d->deviceAudioMicrophoneIface()->call("setVolume", QVariant::fromValue(volume));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getWirelessPowerSave()
{
    QDBusReply<int> reply = d->deviceAudioHeadphoneIface()->call("getWirelessPowerSave");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setWirelessPowerSave(int minutes)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setWirelessPowerSave", QVariant::fromValue(minutes));
    handleDBusReply(reply, Q_FUNC_INFO);
}

bool Device::getUltraLowLatency()
{
    QDBusReply<bool> reply = d->deviceAudioHeadphoneIface()->call("getUltraLowLatency");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setUltraLowLatency(bool enabled)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setUltraLowLatency", QVariant::fromValue(enabled));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QVector<int> Device::getHeadphoneEq()
{
    QDBusReply<QVector<int>> reply = d->deviceAudioEqualizerIface()->call("getHeadphoneEQ");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setHeadphoneEq(QVector<int> bands)
{
    QDBusReply<void> reply = d->deviceAudioEqualizerIface()->call("setHeadphoneEQ", QVariant::fromValue(bands));
    handleDBusReply(reply, Q_FUNC_INFO);
}

bool Device::getThxSpatialAudio()
{
    QDBusReply<bool> reply = d->deviceAudioEffectsIface()->call("getThxSpatialAudio");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setThxSpatialAudio(bool enabled)
{
    QDBusReply<void> reply = d->deviceAudioEffectsIface()->call("setThxSpatialAudio", QVariant::fromValue(enabled));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getSidetone()
{
    QDBusReply<int> reply = d->deviceAudioHeadphoneIface()->call("getSidetone");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setSidetone(int level)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setSidetone", QVariant::fromValue(level));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QVector<int> Device::getMicEq()
{
    QDBusReply<QVector<int>> reply = d->deviceAudioEqualizerIface()->call("getMicEQ");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setMicEq(QVector<int> bands)
{
    QDBusReply<void> reply = d->deviceAudioEqualizerIface()->call("setMicEQ", QVariant::fromValue(bands));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getMicEqPreset()
{
    QDBusReply<int> reply = d->deviceAudioEqualizerIface()->call("getMicEQPreset");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setMicEqPreset(int preset)
{
    QDBusReply<void> reply = d->deviceAudioEqualizerIface()->call("setMicEQPreset", QVariant::fromValue(preset));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getAudioFunctionButton()
{
    QDBusReply<int> reply = d->deviceAudioHeadphoneIface()->call("getAudioFunctionButton");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setAudioFunctionButton(int mode)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setAudioFunctionButton", QVariant::fromValue(mode));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getGameChatBalance()
{
    QDBusReply<int> reply = d->deviceAudioHeadphoneIface()->call("getGameChatBalance");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setGameChatBalance(int balance)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setGameChatBalance", QVariant::fromValue(balance));
    handleDBusReply(reply, Q_FUNC_INFO);
}

int Device::getInCallAudioMix()
{
    QDBusReply<int> reply = d->deviceAudioHeadphoneIface()->call("getInCallAudioMix");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setInCallAudioMix(int mode)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setInCallAudioMix", QVariant::fromValue(mode));
    handleDBusReply(reply, Q_FUNC_INFO);
}

bool Device::getAudioPrompts()
{
    QDBusReply<bool> reply = d->deviceAudioHeadphoneIface()->call("getAudioPrompts");
    return handleDBusReply(reply, Q_FUNC_INFO);
}

void Device::setAudioPrompts(bool enabled)
{
    QDBusReply<void> reply = d->deviceAudioHeadphoneIface()->call("setAudioPrompts", QVariant::fromValue(enabled));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QPair<int, int> Device::getAnc()
{
    QDBusMessage reply = d->deviceAudioEffectsIface()->call("getAnc");
    if (reply.type() == QDBusMessage::ErrorMessage) {
        throw libopenrazer::DBusException(reply.errorName(), reply.errorMessage());
    }
    auto args = reply.arguments();
    int mode = args.size() > 0 ? args.at(0).toInt() : 0;
    int level = args.size() > 1 ? args.at(1).toInt() : 1;
    return { mode, level };
}

void Device::setAnc(int mode, int level)
{
    QDBusReply<void> reply = d->deviceAudioEffectsIface()->call("setAnc",
            QVariant::fromValue(mode), QVariant::fromValue(level));
    handleDBusReply(reply, Q_FUNC_INFO);
}

QDBusInterface *DevicePrivate::deviceMiscIface()
{
    if (ifaceMisc == nullptr) {
        ifaceMisc = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.misc",
                                       OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceMisc->isValid()) {
        fprintf(stderr, "%s\n",
                qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceMisc;
}

QDBusInterface *DevicePrivate::deviceDpiIface()
{
    if (ifaceDpi == nullptr) {
        ifaceDpi = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.dpi",
                                      OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceDpi->isValid()) {
        fprintf(stderr, "%s\n",
                qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceDpi;
}

QDBusInterface *DevicePrivate::devicePowerIface()
{
    if (ifacePower == nullptr) {
        ifacePower = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.power",
                                        OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifacePower->isValid()) {
        fprintf(stderr, "%s\n",
                qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifacePower;
}

QDBusInterface *DevicePrivate::deviceLightingChromaIface()
{
    if (ifaceLightingChroma == nullptr) {
        ifaceLightingChroma = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.lighting.chroma",
                                                 OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceLightingChroma->isValid()) {
        fprintf(stderr, "%s\n",
                qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceLightingChroma;
}

QDBusInterface *DevicePrivate::deviceAudioMicrophoneIface()
{
    if (ifaceAudioMicrophone == nullptr) {
        ifaceAudioMicrophone = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.audio.microphone",
                                                  OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceAudioMicrophone->isValid()) {
        fprintf(stderr, "%s\n", qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceAudioMicrophone;
}

QDBusInterface *DevicePrivate::deviceAudioHeadphoneIface()
{
    if (ifaceAudioHeadphone == nullptr) {
        ifaceAudioHeadphone = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.audio.headphone",
                                                 OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceAudioHeadphone->isValid()) {
        fprintf(stderr, "%s\n", qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceAudioHeadphone;
}

QDBusInterface *DevicePrivate::deviceAudioEqualizerIface()
{
    if (ifaceAudioEqualizer == nullptr) {
        ifaceAudioEqualizer = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.audio.equalizer",
                                                 OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceAudioEqualizer->isValid()) {
        fprintf(stderr, "%s\n", qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceAudioEqualizer;
}

QDBusInterface *DevicePrivate::deviceAudioEffectsIface()
{
    if (ifaceAudioEffects == nullptr) {
        ifaceAudioEffects = new QDBusInterface(OPENRAZER_SERVICE_NAME, mObjectPath.path(), "razer.device.audio.effects",
                                               OPENRAZER_DBUS_BUS, mParent);
    }
    if (!ifaceAudioEffects->isValid()) {
        fprintf(stderr, "%s\n", qPrintable(OPENRAZER_DBUS_BUS.lastError().message()));
    }
    return ifaceAudioEffects;
}

}

}
