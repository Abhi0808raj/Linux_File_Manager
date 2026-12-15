#include "gui/breadcrumb_bar.hpp"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QStackedLayout>
#include <QStyle>

#include "controllers/location_input.hpp"
#include "gui/file_format.hpp"
#include "gui/icon_widget.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

BreadcrumbBar::BreadcrumbBar(QWidget* parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("breadcrumb"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::IBeamCursor);

    stack_ = new QStackedLayout(this);

    crumbs_ = new QWidget(this);
    crumbs_->setCursor(Qt::IBeamCursor);
    crumbLayout_ = new QHBoxLayout(crumbs_);
    stack_->addWidget(crumbs_);

    edit_ = new QLineEdit(this);
    edit_->setProperty("variant", QStringLiteral("bare"));
    edit_->setAccessibleName(tr("Location"));
    edit_->installEventFilter(this);
    connect(edit_, &QLineEdit::returnPressed, this, &BreadcrumbBar::commitEdit);
    stack_->addWidget(edit_);

    applyMetrics();
    connect(&Theme::instance(), &Theme::changed, this, &BreadcrumbBar::applyMetrics);
}

void BreadcrumbBar::applyMetrics()
{
    const Theme& theme = Theme::instance();
    setFixedHeight(theme.metrics().controlHeight);
    // FM / Breadcrumb: 12 px left, 8 px right, 4 px between items.
    crumbLayout_->setContentsMargins(theme.space(12), 0, theme.space(8), 0);
    crumbLayout_->setSpacing(theme.space(4));
    edit_->setTextMargins(theme.space(12), 0, theme.space(8), 0);
}

QList<QPair<QString, QString>> BreadcrumbBar::segments(const QString& path)
{
    QList<QPair<QString, QString>> all;
    for (const QString& target : breadcrumbPaths(path)) {
        // The first crumb is home or "/", named "Home" or "Computer".
        all.append({all.isEmpty() ? FileFormat::folderName(target)
                                  : target.section(QLatin1Char('/'), -1),
                    target});
    }

    if (all.size() <= 3) return all;
    // Deep path: "…" (the folder above the parent), parent, current.
    const int n = all.size();
    return {{QStringLiteral("…"), all.at(n - 3).second}, all.at(n - 2), all.at(n - 1)};
}

void BreadcrumbBar::setPath(const QString& path)
{
    path_ = path;
    if (stack_->currentWidget() == edit_) cancelEdit();
    rebuild();
}

void BreadcrumbBar::rebuild()
{
    while (QLayoutItem* item = crumbLayout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();  // deleteLater waits for the event loop
            w->deleteLater();
        }
        delete item;
    }

    const auto parts = segments(path_);
    for (int i = 0; i < parts.size(); ++i) {
        const auto& [label, target] = parts.at(i);
        const bool last = i == parts.size() - 1;
        if (last) {
            auto* current = new QLabel(label, crumbs_);
            current->setProperty("textStyle", QStringLiteral("label"));
            current->setToolTip(target);
            crumbLayout_->addWidget(current);
        } else {
            auto* button = new QPushButton(label, crumbs_);
            button->setProperty("variant", QStringLiteral("crumb"));
            button->setCursor(Qt::PointingHandCursor);
            button->setToolTip(target);
            const QString destination = target;
            connect(button, &QPushButton::clicked, this,
                    [this, destination] { emit pathRequested(destination); });
            crumbLayout_->addWidget(button);
            crumbLayout_->addWidget(new IconWidget(Theme::icon(QStringLiteral("chevron_right")),
                                                   WorkspaceLayout::kSmallIconSize, crumbs_));
        }
    }
    crumbLayout_->addStretch(1);
}

void BreadcrumbBar::startEditing()
{
    edit_->setText(path_);
    setError(false);
    stack_->setCurrentWidget(edit_);
    edit_->setFocus(Qt::ShortcutFocusReason);
    edit_->selectAll();
}

void BreadcrumbBar::commitEdit()
{
    const QString folder = typedFolder(edit_->text());
    if (folder.isEmpty()) {
        setError(true);  // keep the typed path so it can be corrected
        return;
    }
    cancelEdit();
    emit pathRequested(folder);
}

void BreadcrumbBar::cancelEdit()
{
    setError(false);
    stack_->setCurrentWidget(crumbs_);
}

void BreadcrumbBar::setError(bool error)
{
    if (property("error").toBool() == error) return;
    setProperty("error", error);
    style()->unpolish(this);
    style()->polish(this);
}

void BreadcrumbBar::mousePressEvent(QMouseEvent* event)
{
    // A click on empty space (not on a segment) edits the path.
    if (event->button() == Qt::LeftButton && stack_->currentWidget() == crumbs_) {
        startEditing();
        return;
    }
    QFrame::mousePressEvent(event);
}

bool BreadcrumbBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == edit_) {
        if (event->type() == QEvent::KeyPress
            && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
            cancelEdit();
            return true;
        }
        if (event->type() == QEvent::FocusOut && stack_->currentWidget() == edit_) {
            cancelEdit();
        }
    }
    return QFrame::eventFilter(watched, event);
}
