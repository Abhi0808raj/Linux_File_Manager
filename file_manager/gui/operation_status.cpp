#include "gui/operation_status.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QProgressBar>

#include "gui/icon_widget.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

OperationStatus::OperationStatus(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("operationStatus"));
    setCursor(Qt::PointingHandCursor);
    setToolTip(tr("Show file operations"));

    const Theme& theme = Theme::instance();
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(theme.space(8));

    progress_ = new QProgressBar(this);
    progress_->setObjectName(QStringLiteral("operationProgress"));
    progress_->setTextVisible(false);
    progress_->setRange(0, 100);
    progress_->setFixedSize(WorkspaceLayout::kProgressWidth, theme.space(4));
    layout->addWidget(progress_, 0, Qt::AlignVCenter);

    icon_ = new IconWidget(Theme::icon(QStringLiteral("error"), QStringLiteral("error")),
                           WorkspaceLayout::kSmallIconSize, this);
    layout->addWidget(icon_, 0, Qt::AlignVCenter);

    label_ = new QLabel(this);
    label_->setObjectName(QStringLiteral("operationLabel"));
    label_->setProperty("textStyle", QStringLiteral("caption"));
    layout->addWidget(label_);

    clear();
}

void OperationStatus::showProgress(const QString& label, int percent)
{
    error_ = false;
    if (percent < 0) {
        progress_->setRange(0, 0);
    } else {
        progress_->setRange(0, 100);
        progress_->setValue(qBound(0, percent, 100));
    }
    progress_->show();
    icon_->hide();
    label_->setText(label);
    setAccessibleName(label);
    show();
}

void OperationStatus::showError(const QString& message)
{
    error_ = true;
    progress_->hide();
    icon_->show();
    label_->setText(message);
    setAccessibleName(message);
    show();
}

void OperationStatus::clear()
{
    error_ = false;
    label_->clear();
    hide();
}

QString OperationStatus::text() const
{
    return label_->text();
}

void OperationStatus::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit clicked();
    QWidget::mouseReleaseEvent(event);
}
