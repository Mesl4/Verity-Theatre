#ifndef DIALOGSTYLE_H
#define DIALOGSTYLE_H

#include <QString>

inline QString dialogStyleSheet()
{
    return QStringLiteral(
        "QDialog { background: #ffffff; }"
        "QLineEdit, QComboBox, QDateEdit, QTimeEdit, QSpinBox {"
        "   min-height: 20px; padding: 6px 9px; border: 1px solid #dbe3ef; border-radius: 7px;"
        "   color: #0f172a; background: #ffffff; selection-background-color: #dbeafe; }"
        "QLineEdit:hover, QComboBox:hover, QDateEdit:hover, QTimeEdit:hover, QSpinBox:hover { border-color: #94a3b8; }"
        "QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QTimeEdit:focus, QSpinBox:focus { border: 1px solid #3b82f6; }"
        "QComboBox::drop-down, QDateEdit::drop-down {"
        "   subcontrol-origin: padding; subcontrol-position: center right; width: 30px;"
        "   border: none; border-left: 1px solid #eef2f7; border-top-right-radius: 7px; border-bottom-right-radius: 7px; }"
        "QComboBox::down-arrow, QDateEdit::down-arrow { image: url(:/icons/chevron-down.svg); width: 12px; height: 12px; }"
        "QComboBox QAbstractItemView { color: #0f172a; background: #ffffff; border: 1px solid #dbe3ef;"
        "   selection-background-color: #eff6ff; selection-color: #1d4ed8; outline: 0; padding: 4px; }"
        "QDateEdit::up-button, QDateEdit::down-button, QTimeEdit::up-button, QTimeEdit::down-button {"
        "   subcontrol-origin: border; width: 0; border: none; }"
        "QSpinBox::up-button, QSpinBox::down-button {"
        "   subcontrol-origin: border; width: 26px; border: none; background: transparent; }"
        "QSpinBox::up-button { subcontrol-position: top right; }"
        "QSpinBox::down-button { subcontrol-position: bottom right; }"
        "QSpinBox::up-arrow { image: url(:/icons/chevron-up.svg); width: 10px; height: 7px; }"
        "QSpinBox::down-arrow { image: url(:/icons/chevron-down.svg); width: 10px; height: 7px; }"
        "QPushButton#save { min-height: 18px; background: #3b82f6; color: #ffffff; font-weight: 600;"
        "   border: 1px solid #3b82f6; border-radius: 7px; padding: 8px 14px; }"
        "QPushButton#save:hover { background: #2563eb; border-color: #2563eb; }"
        "QPushButton#save:pressed { background: #1d4ed8; }"
        "QPushButton#cancel { min-height: 18px; background: #ffffff; color: #334155; font-weight: 600;"
        "   border: 1px solid #dbe3ef; border-radius: 7px; padding: 8px 14px; }"
        "QPushButton#cancel:hover { background: #f8fafc; border-color: #cbd5e1; }"
        "QPushButton#cancel:pressed { background: #f1f5f9; }"
        "QScrollBar:vertical { background: #f8fafc; width: 10px; margin: 2px; border: none; border-radius: 5px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; min-height: 28px; border-radius: 5px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; border: none; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
        "QScrollBar:horizontal { background: #f8fafc; height: 10px; margin: 2px; border: none; border-radius: 5px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; min-width: 28px; border-radius: 5px; }"
        "QScrollBar::handle:horizontal:hover { background: #94a3b8; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; border: none; }"
        "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
        "QTabWidget::pane { background: #ffffff; border: 1px solid #dbe3ef; border-radius: 8px; top: -1px; }"
        "QTabBar::tab { background: #f1f5f9; color: #475569; font-size: 12px; padding: 8px 14px;"
        "   border: 1px solid #dbe3ef; border-bottom: none; border-top-left-radius: 6px;"
        "   border-top-right-radius: 6px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #ffffff; color: #1d4ed8; font-weight: 600; }"
        "QTabBar::tab:hover:!selected { background: #e0e7ff; }"
        "QTableWidget, QTableView { background: #ffffff; color: #0f172a; border: 1px solid #e2e8f0;"
        "   border-radius: 6px; gridline-color: #e2e8f0; selection-background-color: #dbeafe;"
        "   selection-color: #0f172a; }"
        "QHeaderView::section { background: #f8fafc; color: #334155; padding: 6px 8px;"
        "   border: none; border-right: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0;"
        "   font-weight: 600; }"
        "QTableCornerButton::section { background: #f8fafc; border: none; }"
        "QTableWidget::item { padding: 4px 6px; border: none; background: #ffffff; color: #0f172a; }"
        "QTableWidget::item:selected { background: #dbeafe; color: #0f172a; }");
}

#endif // DIALOGSTYLE_H
