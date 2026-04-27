//-----------------------------------------------------------------------------
//  @file   vtoolbuttonholerow.h
//  @author James Fifer
//  @date   2026
//
//  @copyright
//  Copyright (C) 2017 - 2026 Seamly, LLC
//  https://github.com/fashionfreedom/seamly2d
//
//  @brief
//  Seamly2D is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  Seamly2D is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with Seamly2D. If not, see <http://www.gnu.org/licenses/>.
//-----------------------------------------------------------------------------

#ifndef VTOOLBUTTONHOLEROW_H
#define VTOOLBUTTONHOLEROW_H

#include <QGraphicsItem>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include "vdrawtool.h"
#include "../vmisc/def.h"

template <class T> class QSharedPointer;

// Geometry for one buttonhole slit.
// Kept intentionally generic for future PathDistributedElement generalisation.
struct ButtonholeSegment
{
    QPointF center;        // midpoint on path (after normalOffset applied)
    QPointF start;         // one end of slit
    QPointF end;           // other end of slit
    qreal   tangentAngle;  // normalised curve tangent at this position (degrees)
    qreal   slitAngle;     // tangentAngle + formulaAngle — actual drawn orientation
};

class VToolButtonholeRow : public VDrawTool, public QGraphicsItem
{
    Q_OBJECT
public:
    enum PathMode    { Straight, Curve };
    enum StartFrom   { FromStart, FromEnd };
    enum SpacingMode { ByCount, BySpacing };
    enum DistMode    { EdgeOffsets, Centered };

    static const QString ToolType;

    virtual void    setDialog() override;

    static VToolButtonholeRow *Create(QSharedPointer<DialogTool> dialog,
                                      VMainGraphicsScene *scene,
                                      VAbstractPattern *doc,
                                      VContainer *data);

    static VToolButtonholeRow *Create(quint32          _id,
                                      PathMode         mode,
                                      quint32          firstPointId,
                                      quint32          secondPointId,
                                      quint32          curveId,
                                      StartFrom        startFrom,
                                      SpacingMode      spacingMode,
                                      const QString   &formulaCount,
                                      const QString   &formulaSpacing,
                                      DistMode         distMode,
                                      const QString   &formulaTopOffset,
                                      const QString   &formulaBottomOffset,
                                      const QString   &formulaSize,
                                      const QString   &formulaAngle,
                                      const QString   &formulaOffsetFromPath,
                                      VMainGraphicsScene *scene,
                                      VAbstractPattern *doc,
                                      VContainer *data,
                                      const Document  &parse,
                                      const Source    &typeCreation);

    virtual int     type() const override { return Type; }
    enum { Type = UserType + static_cast<int>(Tool::ButtonholeRow) };

    virtual QString getTagName() const override;

    // QGraphicsItem interface
    virtual QRectF  boundingRect() const override;
    virtual void    paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                          QWidget *widget = nullptr) override;

    virtual void    ShowVisualization(bool show) override;
    virtual void    GroupVisibility(quint32 object, bool visible) override;

    // Read-only access to computed segments (for export)
    const QVector<ButtonholeSegment> &getSegments() const;

public slots:
    virtual void    FullUpdateFromFile() override;
    virtual void    ShowTool(quint32 id, bool enable) override;
    virtual void    Disable(bool disable, const QString &draftBlockName) override;
    virtual void    AllowHover(bool enabled) override;
    virtual void    AllowSelecting(bool enabled) override;

protected slots:
    virtual void    showContextMenu(QGraphicsSceneContextMenuEvent *event,
                                    quint32 id = NULL_ID) override;

protected:
    virtual void    contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    virtual void    AddToFile() override;
    virtual void    hoverEnterEvent(QGraphicsSceneHoverEvent *event) override;
    virtual void    hoverLeaveEvent(QGraphicsSceneHoverEvent *event) override;
    virtual void    RemoveReferens() override;
    virtual QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
    virtual void    keyReleaseEvent(QKeyEvent *event) override;
    virtual void    SaveDialog(QDomElement &domElement) override;
    virtual void    SaveOptions(QDomElement &tag, QSharedPointer<VGObject> &obj) override;
    virtual void    ReadToolAttributes(const QDomElement &domElement) override;
    virtual void    SetVisualization() override;
    virtual QString makeToolTip() const override;

private:
    Q_DISABLE_COPY(VToolButtonholeRow)

    PathMode    m_mode;
    quint32     m_firstPointId;
    quint32     m_secondPointId;
    quint32     m_curveId;
    StartFrom   m_startFrom;
    SpacingMode m_spacingMode;
    QString     m_formulaCount;
    QString     m_formulaSpacing;
    DistMode    m_distMode;
    QString     m_formulaTopOffset;
    QString     m_formulaBottomOffset;
    QString     m_formulaSize;
    QString     m_formulaAngle;
    QString     m_formulaOffsetFromPath;

    mutable QVector<ButtonholeSegment> m_segments;
    mutable bool                       m_dirty;
    mutable QRectF                     m_boundingRect;

    VToolButtonholeRow(VAbstractPattern *doc, VContainer *data, quint32 id,
                       PathMode mode,
                       quint32 firstPointId, quint32 secondPointId, quint32 curveId,
                       StartFrom startFrom, SpacingMode spacingMode,
                       const QString &formulaCount, const QString &formulaSpacing,
                       DistMode distMode,
                       const QString &formulaTopOffset, const QString &formulaBottomOffset,
                       const QString &formulaSize, const QString &formulaAngle,
                       const QString &formulaOffsetFromPath,
                       const Source &typeCreation,
                       QGraphicsItem *parent = nullptr);

    void RebuildSegments() const;
    void DrawSlit(QPainter *painter, const ButtonholeSegment &seg) const;
};

#endif // VTOOLBUTTONHOLEROW_H
