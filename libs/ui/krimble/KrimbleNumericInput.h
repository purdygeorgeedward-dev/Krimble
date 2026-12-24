// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QAbstractSpinBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QIntValidator>
#include <QDoubleValidator>

// Numeric widgets use the platform numeric keyboard, not Android's text editing
// menu/handles. Do not change validators, values, ranges or ordinary text editors.
namespace KrimbleNumericInput {
inline QAbstractSpinBox *numberSpin(QWidget *widget)
{
    for (QWidget *w = widget; w; w = w->parentWidget()) {
        if (auto *spin = qobject_cast<QAbstractSpinBox *>(w)) {
            return (qobject_cast<QSpinBox *>(spin) || qobject_cast<QDoubleSpinBox *>(spin)) ? spin : nullptr;
        }
    }
    return nullptr;
}

inline void applyHints(QWidget *widget, Qt::InputMethodHints numericHint)
{
    auto hints = widget->inputMethodHints();
    // Non-decimal and scientific fields keep their original character set.
    if (numericHint != Qt::ImhNone) {
        hints &= ~Qt::InputMethodHints(Qt::ImhExclusiveInputMask);
        hints |= numericHint;
    }
    hints |= Qt::ImhNoEditMenu | Qt::ImhNoTextHandles | Qt::ImhNoPredictiveText;
    if (widget->inputMethodHints() != hints) widget->setInputMethodHints(hints);
    if (widget->contextMenuPolicy() != Qt::PreventContextMenu)
        widget->setContextMenuPolicy(Qt::PreventContextMenu);
}

inline bool configure(QWidget *widget)
{
    if (!widget) return false;
    if (auto *spin = numberSpin(widget)) {
        auto hint = Qt::InputMethodHints(Qt::ImhFormattedNumbersOnly);
        if (auto *integer = qobject_cast<QSpinBox *>(spin)) {
            if (integer->displayIntegerBase() != 10) hint = Qt::ImhNone;
            else if (integer->minimum() >= 0) hint = Qt::ImhDigitsOnly;
        }
        applyHints(spin, hint);
        if (auto *edit = spin->findChild<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly))
            applyHints(edit, hint);
        return true;
    }

    auto *edit = qobject_cast<QLineEdit *>(widget);
    if (!edit || qobject_cast<QAbstractSpinBox *>(edit->parentWidget())) return false;
    Qt::InputMethodHints hint = Qt::ImhNone;
    if (const auto *validator = qobject_cast<const QIntValidator *>(edit->validator())) {
        hint = validator->bottom() >= 0 ? Qt::ImhDigitsOnly : Qt::ImhFormattedNumbersOnly;
    } else if (const auto *validator = qobject_cast<const QDoubleValidator *>(edit->validator())) {
        hint = validator->notation() == QDoubleValidator::ScientificNotation ? Qt::ImhPreferNumbers : Qt::ImhFormattedNumbersOnly;
    } else {
        hint = edit->inputMethodHints() & (Qt::ImhDigitsOnly | Qt::ImhFormattedNumbersOnly);
        if (!hint) return false;
    }
    applyHints(edit, hint);
    return true;
}
} // namespace KrimbleNumericInput
