#include "gui/coming_soon_page.hpp"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

// FM / State panel "Icon badge": 40 px circle in surface-container-high with
// a 24 px icon in on-surface-variant. Painted because radius.pill is capped
// at half the control height in the stylesheet, which is not a circle here.
class StateBadge : public QWidget {
public:
    explicit StateBadge(QWidget* parent)
        : QWidget(parent)
    {
        const int size = Theme::instance().space(40);
        setFixedSize(size, size);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const Theme& theme = Theme::instance();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme.color(QStringLiteral("surface-container-high")));
        painter.drawEllipse(rect());
        const int icon = WorkspaceLayout::kNavIconSize;
        Theme::icon(QStringLiteral("info"))
            .paint(&painter, QRect((width() - icon) / 2, (height() - icon) / 2, icon, icon));
    }
};

} // namespace

ComingSoonPage::ComingSoonPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("comingSoonPage"));
    const Theme& theme = Theme::instance();

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("statePanel"));
    card->setFixedWidth(WorkspaceLayout::kStatePanelWidth);

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(theme.space(24), theme.space(24), theme.space(24), theme.space(24));
    cardLayout->setSpacing(theme.space(12));

    cardLayout->addWidget(new StateBadge(card));

    auto* text = new QVBoxLayout;
    text->setSpacing(theme.space(4));
    title_ = new QLabel(card);
    title_->setObjectName(QStringLiteral("comingSoonTitle"));
    title_->setProperty("textStyle", QStringLiteral("subtitle"));
    title_->setWordWrap(true);
    text->addWidget(title_);
    auto* body = new QLabel(tr("This part of File Manager isn't built yet. "
                               "Your files and folders are unchanged."), card);
    body->setProperty("textStyle", QStringLiteral("body"));
    body->setWordWrap(true);
    text->addWidget(body);
    cardLayout->addLayout(text);

    back_ = new QPushButton(tr("Back to files"), card);
    back_->setObjectName(QStringLiteral("comingSoonBack"));
    back_->setProperty("variant", QStringLiteral("text"));
    back_->setCursor(Qt::PointingHandCursor);
    connect(back_, &QPushButton::clicked, this, &ComingSoonPage::backRequested);
    cardLayout->addWidget(back_, 0, Qt::AlignLeft);

    // Centered with stretches, not alignment flags: an aligned item is asked
    // for its height at the page's full width, which would lay the wrapped
    // text out on one line and squeeze the card.
    auto* row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(card);
    row->addStretch(1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, theme.space(64), 0, 0);
    layout->addLayout(row);
    layout->addStretch(1);

    auto* escape = new QAction(this);
    escape->setShortcut(QKeySequence(Qt::Key_Escape));
    escape->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(escape, &QAction::triggered, this, &ComingSoonPage::backRequested);
    addAction(escape);

    // The page itself takes focus when shown, so Escape works and the card
    // opens without a focus ring on "Back to files" (Tab reaches it).
    setFocusPolicy(Qt::ClickFocus);
}

void ComingSoonPage::showFeature(const QString& feature)
{
    feature_ = feature;
    title_->setText(tr("%1 is coming soon").arg(feature));
    title_->setAccessibleName(title_->text());
}
