#pragma once

#include <functional>

class QWidget;

QWidget *makeToolset(QWidget *parent, std::function<void()> closePage);
