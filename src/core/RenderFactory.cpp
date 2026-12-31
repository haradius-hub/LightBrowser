// SPDX-License-Identifier: GPL-3.0-or-later
#include "RenderFactory.h"
#include "../render/qtwebengine/QtWebEngineView.h"

#include <stdexcept>

std::unique_ptr<AbstractWebView> RenderFactory::create(RenderBackend backend)
{
    switch (backend) {
    case RenderBackend::QtWebEngine:
        return std::make_unique<QtWebEngineView>();
    }
    throw std::invalid_argument("Unsupported rendering backend");
}
