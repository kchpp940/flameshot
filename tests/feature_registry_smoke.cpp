// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

// Smoke test for FeatureRegistry runtime status updates
// Build: g++ -std=c++17 -I../src -I. tests/feature_registry_smoke.cpp
//        src/utils/featureregistry.cpp -fPIC $(pkg-config --cflags --libs Qt5Core Qt5DBus Qt5Gui Qt5Widgets)
//        -DQT_NO_KEYWORDS -o feature_registry_smoke

#include "utils/featureregistry.h"

#include <QCoreApplication>
#include <QDebug>
#include <QObject>
#include <QSignalSpy>
#include <QTimer>

#include <cassert>
#include <iostream>

using FR = FeatureRegistry;

struct TestListener : QObject
{
    int signalCount = 0;
    FR::Feature lastFeature = FR::FeatureCount;
    FR::Status lastStatus = FR::Available;

    TestListener(FR* reg)
    {
        connect(reg, &FR::featureStatusChanged, [&](FR::Feature f, FR::Status s) {
            ++signalCount;
            lastFeature = f;
            lastStatus = s;
            qDebug() << "  Signal:" << static_cast<int>(f)
                     << "Status:" << static_cast<int>(s);
        });
    }
};

bool test_imgur_failure_update()
{
    std::cout << "Test 1: Imgur upload failure -> registry update\n";
    FR* reg = FR::instance();
    TestListener listener(reg);

    // Baseline: check initial status (depends on compile flags)
    FR::Status initialStatus = reg->status(FR::ImgurUpload);
    qDebug() << "  Initial ImgurUpload status:" << static_cast<int>(initialStatus);

    // Only test if Imgur isn't already CompiledOut
    if (initialStatus == FR::CompiledOut) {
        std::cout << "  SKIP: Imgur compiled out, cannot test runtime changes\n";
        return true;
    }

    // Simulate a network error
    reg->setStatus(FR::ImgurUpload,
                   FR::Disabled,
                   "Network error: Connection refused");

    // Verify state change
    if (reg->status(FR::ImgurUpload) != FR::Disabled) {
        std::cerr << "  FAIL: status not set to Disabled\n";
        return false;
    }
    if (!reg->statusMessage(FR::ImgurUpload).contains("Connection refused")) {
        std::cerr << "  FAIL: status message doesn't contain error detail\n";
        return false;
    }
    if (listener.signalCount != 1 || listener.lastFeature != FR::ImgurUpload ||
        listener.lastStatus != FR::Disabled) {
        std::cerr << "  FAIL: signal not emitted correctly\n";
        return false;
    }

    // Clear status and verify
    reg->clearStatus(FR::ImgurUpload);
    if (reg->status(FR::ImgurUpload) != FR::Available) {
        std::cerr << "  FAIL: clearStatus didn't restore Available\n";
        return false;
    }
    if (listener.signalCount != 2) {
        std::cerr << "  FAIL: clearStatus didn't emit signal\n";
        return false;
    }

    std::cout << "  PASS\n";
    return true;
}

bool test_shortcut_registration_failure()
{
    std::cout << "Test 2: Shortcut registration failure -> registry update\n";
    FR* reg = FR::instance();
    TestListener listener(reg);

    FR::Status initialStatus = reg->status(FR::GlobalShortcuts);
    qDebug() << "  Initial GlobalShortcuts status:"
             << static_cast<int>(initialStatus);

    if (initialStatus == FR::CompiledOut || initialStatus == FR::PlatformNA) {
        std::cout << "  SKIP: GlobalShortcuts not available on this platform\n";
        return true;
    }

    // Simulate registration failure
    reg->setStatus(FR::GlobalShortcuts,
                   FR::Disabled,
                   "Failed to register Print Screen hotkey: "
                   "RegisterHotKey() returned 0");

    if (reg->status(FR::GlobalShortcuts) != FR::Disabled) {
        std::cerr << "  FAIL: status not set to Disabled\n";
        return false;
    }
    if (!reg->statusMessage(FR::GlobalShortcuts).contains("Print Screen")) {
        std::cerr << "  FAIL: status message doesn't contain error detail\n";
        return false;
    }
    if (listener.signalCount != 1) {
        std::cerr << "  FAIL: signal not emitted\n";
        return false;
    }

    // Clear and verify
    reg->clearStatus(FR::GlobalShortcuts);
    if (reg->status(FR::GlobalShortcuts) != FR::Available) {
        std::cerr << "  FAIL: clearStatus didn't restore Available\n";
        return false;
    }

    std::cout << "  PASS\n";
    return true;
}

bool test_portal_timeout_failure()
{
    std::cout << "Test 3: Portal timeout -> DBus feature update\n";
    FR* reg = FR::instance();
    TestListener listener(reg);

    FR::Status initialStatus = reg->status(FR::DBus);
    qDebug() << "  Initial DBus status:" << static_cast<int>(initialStatus);

    if (initialStatus == FR::CompiledOut || initialStatus == FR::PlatformNA) {
        std::cout << "  SKIP: DBus not available on this platform\n";
        return true;
    }

    // Simulate screenshot portal timeout
    reg->setStatus(FR::DBus,
                   FR::Disabled,
                   "Screenshot portal timed out after 30 seconds");

    if (reg->status(FR::DBus) != FR::Disabled) {
        std::cerr << "  FAIL: status not set to Disabled\n";
        return false;
    }
    if (!reg->statusMessage(FR::DBus).contains("30 seconds")) {
        std::cerr << "  FAIL: status message doesn't contain timeout detail\n";
        return false;
    }
    if (listener.signalCount != 1) {
        std::cerr << "  FAIL: signal not emitted\n";
        return false;
    }

    // Clear and verify
    reg->clearStatus(FR::DBus);
    if (reg->status(FR::DBus) != FR::Available) {
        std::cerr << "  FAIL: clearStatus didn't restore Available\n";
        return false;
    }

    std::cout << "  PASS\n";
    return true;
}

bool test_no_overwrite_compiledout()
{
    std::cout << "Test 4: CompiledOut/PlatformNA cannot be overwritten\n";
    FR* reg = FR::instance();
    TestListener listener(reg);

    // Find a feature that is CompiledOut or PlatformNA
    FR::Feature target = FR::FeatureCount;
    for (int i = 0; i < FR::FeatureCount; ++i) {
        auto f = static_cast<FR::Feature>(i);
        auto s = reg->status(f);
        if (s == FR::CompiledOut || s == FR::PlatformNA) {
            target = f;
            break;
        }
    }

    if (target == FR::FeatureCount) {
        std::cout << "  SKIP: no CompiledOut/PlatformNA feature found\n";
        return true;
    }

    QString originalMsg = reg->statusMessage(target);
    qDebug() << "  Testing feature" << static_cast<int>(target)
             << "original msg:" << originalMsg;

    // Attempt to overwrite
    reg->setStatus(target, FR::Disabled, "Should not change");

    if (reg->status(target) == FR::Disabled) {
        std::cerr << "  FAIL: CompiledOut/PlatformNA was overwritten\n";
        return false;
    }

    // clearStatus should also have no effect
    int oldSignalCount = listener.signalCount;
    reg->clearStatus(target);
    if (listener.signalCount != oldSignalCount) {
        std::cerr << "  FAIL: clearStatus emitted signal for CompiledOut\n";
        return false;
    }

    std::cout << "  PASS\n";
    return true;
}

bool test_feature_report_contains_updates()
{
    std::cout << "Test 5: featureReport() reflects runtime updates\n";
    FR* reg = FR::instance();

    // Set a known failure state
    if (reg->status(FR::ImgurUpload) != FR::CompiledOut &&
        reg->status(FR::ImgurUpload) != FR::PlatformNA) {
        reg->setStatus(FR::ImgurUpload,
                       FR::Disabled,
                       "Test failure for report");

        QString report = reg->featureReport();
        if (!report.contains("Imgur Upload: disabled")) {
            std::cerr << "  FAIL: report doesn't show Disabled status\n";
            qDebug() << "  Report:" << report;
            return false;
        }
        if (!report.contains("Test failure for report")) {
            std::cerr << "  FAIL: report doesn't show failure message\n";
            return false;
        }

        // Clear for next tests
        reg->clearStatus(FR::ImgurUpload);
    } else {
        std::cout << "  SKIP: ImgurUpload not available for testing\n";
    }

    std::cout << "  PASS\n";
    return true;
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    std::cout << "\n=== FeatureRegistry Smoke Test ===\n\n";

    bool allPassed = true;
    allPassed &= test_imgur_failure_update();
    allPassed &= test_shortcut_registration_failure();
    allPassed &= test_portal_timeout_failure();
    allPassed &= test_no_overwrite_compiledout();
    allPassed &= test_feature_report_contains_updates();

    std::cout << "\n" << (allPassed ? "ALL TESTS PASSED" : "SOME TESTS FAILED")
              << "\n\n";

    // Exit with timer to ensure all signals are processed
    QTimer::singleShot(100, [&]() {
        app.exit(allPassed ? 0 : 1);
    });

    return app.exec();
}
