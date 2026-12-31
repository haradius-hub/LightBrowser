// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AbstractWebView.h"

#include <memory>

enum class RenderBackend
{
    QtWebEngine
};

class RenderFactory
{
public:
    static std::unique_ptr<AbstractWebView> create(RenderBackend backend);
};
