#pragma once

#include <QBoxLayout>
#include <QColor>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QList>

// Shared layout for the rows in the Outputs dock, so every row has the same columns:
// [icon (fixed)] [output name | canvas name (stretch)] [actions (fixed)]
// When the dock gets narrow the canvas name moves below the output name.

constexpr int outputRowIconSize = 36;
constexpr int outputRowGlyphSize = 22;

// QLabel that elides its text instead of forcing a minimum width, full text goes in the tooltip
class ElidedLabel : public QLabel {
public:
	explicit ElidedLabel(const QString &text = QString(), QWidget *parent = nullptr);
	void setFullText(const QString &text);
	QString fullText() const { return full; }
	QSize minimumSizeHint() const override;
	QSize sizeHint() const override;

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	QString full;
	void updateElided();
};

class OutputRowLabels : public QWidget {
public:
	OutputRowLabels(const QString &name, const QString &canvas, QWidget *parent = nullptr);
	ElidedLabel *nameLabel() const { return name; }
	ElidedLabel *canvasLabel() const { return canvas; }

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	ElidedLabel *name;
	ElidedLabel *canvas;
	QBoxLayout *layout;
	bool stacked = false;
	void setStacked(bool stacked);
};

// icon column, always present so the labels line up even for rows without an icon
QLabel *CreateOutputRowIcon(const QIcon &icon, bool glyph);
void SetOutputRowIcon(QLabel *label, const QIcon &icon, bool glyph);

// action column, buttons keep their natural width and are right aligned
QWidget *CreateOutputRowActions(const QList<QWidget *> &buttons);
// give all action columns below parent the same minimum width (widest visible row), call after rows change
void SyncOutputRowActionWidths(QWidget *parent);
// invalid color = transparent border, every row keeps the same 2px border so content lines up
void SetOutputRowBorderColor(QFrame *row, const QColor &color);

void SetupOutputRow(QFrame *row, QLabel *icon, OutputRowLabels *labels, QWidget *actions);
