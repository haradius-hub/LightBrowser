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
