#include "gui/search_field.hpp"

#include <QEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QStyle>

#include "gui/icon_widget.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

SearchField::SearchField(const QString& placeholder, QWidget* parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("searchField"));
    setFixedWidth(WorkspaceLayout::kSearchFieldWidth);
    setCursor(Qt::IBeamCursor);

    auto* layout = new QHBoxLayout(this);
    layout->addWidget(new IconWidget(Theme::icon(QStringLiteral("search")),
                                     WorkspaceLayout::kTabIconSize, this));
    edit_ = new QLineEdit(this);
    edit_->setProperty("variant", QStringLiteral("bare"));
    edit_->setPlaceholderText(placeholder);
    edit_->setAccessibleName(placeholder);
    edit_->installEventFilter(this);
    layout->addWidget(edit_, 1);
    setFocusProxy(edit_);

    applyMetrics();
    connect(&Theme::instance(), &Theme::changed, this, &SearchField::applyMetrics);
}

void SearchField::applyMetrics()
{
    const Theme& theme = Theme::instance();
    setFixedHeight(theme.metrics().controlHeight);
    // FM / Field input: 12 px side padding, 8 px between icon and text.
    layout()->setContentsMargins(theme.space(12), 0, theme.space(12), 0);
    layout()->setSpacing(theme.space(8));
}

bool SearchField::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == edit_ && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
        setProperty("focused", event->type() == QEvent::FocusIn);
        style()->unpolish(this);
        style()->polish(this);
    }
    return QFrame::eventFilter(watched, event);
}
