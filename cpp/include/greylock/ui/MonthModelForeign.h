#pragma once

#include "greylock/MonthModel.h"

#include <QQmlEngine>

namespace greylock::ui {

/// The month a date picker or mini month shows, made in QML.
struct MonthModelForeign
{
    Q_GADGET
    QML_FOREIGN(greylock::MonthModel)
    QML_NAMED_ELEMENT(MonthModel)
};

} // namespace greylock::ui
