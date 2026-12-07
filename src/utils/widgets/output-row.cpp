#include "output-row.hpp"

#include <QAbstractButton>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QResizeEvent>
#include <algorithm>

static constexpr int rowMarginH = 6;
static constexpr int rowMarginV = 2;
static constexpr int rowSpacing = 6;
// switch name/canvas to stacked below this width, back to side by side above the second (hysteresis)
static constexpr int stackBelowWidth = 220;
static constexpr int unstackAboveWidth = 240;

ElidedLabel::ElidedLabel(const QString &text, QWidget *parent) : QLabel(parent)
{
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	setFullText(text);
}

void ElidedLabel::setFullText(const QString &text)
{
	full = text;
	updateElided();
	updateGeometry();
}

QSize ElidedLabel::minimumSizeHint() const
{
	QFontMetrics fm(font());
	return QSize(fm.horizontalAdvance(QStringLiteral("M…")), QLabel::minimumSizeHint().height());
}

QSize ElidedLabel::sizeHint() const
{
	QFontMetrics fm(font());
	return QSize(fm.horizontalAdvance(full) + 2, QLabel::sizeHint().height());
}

void ElidedLabel::resizeEvent(QResizeEvent *event)
{
	QLabel::resizeEvent(event);
	updateElided();
}

void ElidedLabel::updateElided()
{
	QFontMetrics fm(font());
	auto elided = fm.elidedText(full, Qt::ElideRight, width());
	if (text() != elided) {
		setText(elided);
	}
	setToolTip(elided == full ? QString() : full);
}

OutputRowLabels::OutputRowLabels(const QString &name_, const QString &canvas_, QWidget *parent) : QWidget(parent)
{
	name = new ElidedLabel(name_);
	canvas = new ElidedLabel(canvas_);
	layout = new QBoxLayout(QBoxLayout::LeftToRight, this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(rowSpacing);
	layout->addWidget(name, 1);
	layout->addWidget(canvas, 1);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void OutputRowLabels::setStacked(bool stacked_)
{
	if (stacked == stacked_) {
		return;
	}
	stacked = stacked_;
	layout->setDirection(stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
	layout->setSpacing(stacked ? 0 : rowSpacing);
	auto f = font();
	if (stacked) {
		if (f.pointSizeF() > 0) {
			f.setPointSizeF(f.pointSizeF() * 0.85);
		} else if (f.pixelSize() > 0) {
			f.setPixelSize(std::max(1, (int)(f.pixelSize() * 0.85)));
		}
	}
	canvas->setFont(f);
	// secondary text when stacked: dim it relative to the name
	auto pal = name->palette();
	if (stacked) {
		auto c = pal.color(QPalette::WindowText);
		c.setAlphaF(0.7f);
		pal.setColor(QPalette::WindowText, c);
	}
	canvas->setPalette(pal);
}

void OutputRowLabels::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	int w = event->size().width();
	if (!stacked && w < stackBelowWidth) {
		setStacked(true);
	} else if (stacked && w > unstackAboveWidth) {
		setStacked(false);
	}
}

void SetOutputRowIcon(QLabel *label, const QIcon &icon, bool glyph)
{
	if (!label) {
		return;
	}
	if (icon.isNull()) {
		label->clear();
		return;
	}
	int size = glyph ? outputRowGlyphSize : outputRowIconSize;
	label->setPixmap(icon.pixmap(size, size));
}

QLabel *CreateOutputRowIcon(const QIcon &icon, bool glyph)
{
	auto label = new QLabel;
	label->setFixedSize(outputRowIconSize, outputRowIconSize);
	label->setAlignment(Qt::AlignCenter);
	SetOutputRowIcon(label, icon, glyph);
	return label;
}

QWidget *CreateOutputRowActions(const QList<QWidget *> &buttons)
{
	auto container = new QWidget;
	container->setObjectName(QStringLiteral("outputRowActions"));
	auto l = new QHBoxLayout(container);
	l->setContentsMargins(0, 0, 0, 0);
	l->setSpacing(0);
	// buttons keep their natural size, right aligned; SyncOutputRowActionWidths gives every
	// row's action column the same minimum width so the labels line up
	l->addStretch(1);
	for (auto b : buttons) {
		l->addWidget(b);
	}
	return container;
}

void SyncOutputRowActionWidths(QWidget *parent)
{
	if (!parent) {
		return;
	}
	auto containers = parent->findChildren<QWidget *>(QStringLiteral("outputRowActions"));
	int width = 0;
	for (auto c : containers) {
		auto row = c->parentWidget();
		if (row && row->isHidden()) {
			continue;
		}
		width = std::max(width, c->layout()->sizeHint().width());
	}
	for (auto c : containers) {
		c->setMinimumWidth(width);
	}
}

static QString rowBorderStyle(const QColor &color)
{
	return QString::fromUtf8(".output-frame { border: 2px solid %1; }")
		.arg(color.isValid() ? color.name(QColor::HexRgb) : QStringLiteral("transparent"));
}

void SetOutputRowBorderColor(QFrame *row, const QColor &color)
{
	if (row) {
		row->setStyleSheet(rowBorderStyle(color));
	}
}

void SetupOutputRow(QFrame *row, QLabel *icon, OutputRowLabels *labels, QWidget *actions)
{
	auto l = new QHBoxLayout;
	l->setContentsMargins(rowMarginH, rowMarginV, rowMarginH, rowMarginV);
	l->setSpacing(rowSpacing);
	l->addWidget(icon);
	l->addWidget(labels, 1);
	l->addWidget(actions);
	row->setLayout(l);
	// every row has the same (transparent unless colored) border so content lines up across rows
	row->setProperty("class", "output-frame");
	if (row->styleSheet().isEmpty()) { // a canvas color may already be set
		SetOutputRowBorderColor(row, QColor());
	}
	// keep rows at their minimum height, extra dock height goes to the spacer below the rows
	row->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}
