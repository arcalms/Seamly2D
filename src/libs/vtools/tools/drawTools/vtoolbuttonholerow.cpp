//-----------------------------------------------------------------------------
//  @file   vtoolbuttonholerow.cpp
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

#include "vtoolbuttonholerow.h"

#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QSharedPointer>
#include <QtMath>
#include <QtDebug>
#include <new>

#include "../../dialogs/tools/dialogbuttonholerow.h"
#include "../../dialogs/tools/dialogtool.h"
#include "../../visualization/visualization.h"
#include "../ifc/exception/vexception.h"
#include "../ifc/ifcdef.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../vgeometry/vabstractcurve.h"
#include "../vgeometry/vpointf.h"
#include "../vmisc/vabstractapplication.h"
#include "../vpatterndb/vcontainer.h"
#include "../vwidgets/vmaingraphicsscene.h"
#include "../vabstracttool.h"
#include "vdrawtool.h"

// XML attribute names specific to this tool
static const QString AttrBHMode            = QStringLiteral("mode");
static const QString AttrBHStartFrom       = QStringLiteral("startFrom");
static const QString AttrBHSpacingMode     = QStringLiteral("spacingMode");
static const QString AttrBHDistMode        = QStringLiteral("distributionMode");
static const QString AttrBHCount           = QStringLiteral("count");
static const QString AttrBHSpacing         = QStringLiteral("spacing");
static const QString AttrBHTopOffset       = QStringLiteral("topOffset");
static const QString AttrBHBottomOffset    = QStringLiteral("bottomOffset");
static const QString AttrBHSize            = QStringLiteral("size");
static const QString AttrBHAngle           = QStringLiteral("angle");
static const QString AttrBHOffsetFromPath  = QStringLiteral("offsetFromPath");
static const QString AttrBHSubtype         = QStringLiteral("subtype");

static const QString ValStraight      = QStringLiteral("straight");
static const QString ValCurve         = QStringLiteral("curve");
static const QString ValFromStart     = QStringLiteral("start");
static const QString ValFromEnd       = QStringLiteral("end");
static const QString ValByCount       = QStringLiteral("byCount");
static const QString ValBySpacing     = QStringLiteral("bySpacing");
static const QString ValEdgeOffsets   = QStringLiteral("edgeOffsets");
static const QString ValCentered      = QStringLiteral("centered");
static const QString ValSubtypeSlit   = QStringLiteral("slit");

// Bar mark length as a fraction of slit size
static const qreal BarFraction = 0.15;

const QString VToolButtonholeRow::ToolType = QStringLiteral("buttonholeRow");

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow::VToolButtonholeRow(VAbstractPattern *doc, VContainer *data, quint32 id,
                                       PathMode mode,
                                       quint32 firstPointId, quint32 secondPointId, quint32 curveId,
                                       StartFrom startFrom, SpacingMode spacingMode,
                                       const QString &formulaCount, const QString &formulaSpacing,
                                       DistMode distMode,
                                       const QString &formulaTopOffset, const QString &formulaBottomOffset,
                                       const QString &formulaSize, const QString &formulaAngle,
                                       const QString &formulaOffsetFromPath,
                                       const Source &typeCreation,
                                       QGraphicsItem *parent)
    : VDrawTool(doc, data, id)
    , QGraphicsItem(parent)
    , m_mode(mode)
    , m_firstPointId(firstPointId)
    , m_secondPointId(secondPointId)
    , m_curveId(curveId)
    , m_startFrom(startFrom)
    , m_spacingMode(spacingMode)
    , m_formulaCount(formulaCount)
    , m_formulaSpacing(formulaSpacing)
    , m_distMode(distMode)
    , m_formulaTopOffset(formulaTopOffset)
    , m_formulaBottomOffset(formulaBottomOffset)
    , m_formulaSize(formulaSize)
    , m_formulaAngle(formulaAngle)
    , m_formulaOffsetFromPath(formulaOffsetFromPath)
    , m_dirty(true)
{
    setFlag(QGraphicsItem::ItemIsFocusable, true);
    setAcceptHoverEvents(true);
    ToolCreation(typeCreation);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::setDialog()
{
    SCASSERT(not m_dialog.isNull())
    QSharedPointer<DialogButtonholeRow> dlg = m_dialog.objectCast<DialogButtonholeRow>();
    SCASSERT(not dlg.isNull())
    dlg->setMode(m_mode);
    dlg->setFirstPointId(m_firstPointId);
    dlg->setSecondPointId(m_secondPointId);
    dlg->setCurveId(m_curveId);
    dlg->setStartFrom(m_startFrom);
    dlg->setSpacingMode(m_spacingMode);
    dlg->setFormulaCount(m_formulaCount);
    dlg->setFormulaSpacing(m_formulaSpacing);
    dlg->setDistMode(m_distMode);
    dlg->setFormulaTopOffset(m_formulaTopOffset);
    dlg->setFormulaBottomOffset(m_formulaBottomOffset);
    dlg->setFormulaSize(m_formulaSize);
    dlg->setFormulaAngle(m_formulaAngle);
    dlg->setFormulaOffsetFromPath(m_formulaOffsetFromPath);
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow *VToolButtonholeRow::Create(QSharedPointer<DialogTool> dialog,
                                               VMainGraphicsScene *scene,
                                               VAbstractPattern *doc,
                                               VContainer *data)
{
    SCASSERT(not dialog.isNull())
    QSharedPointer<DialogButtonholeRow> dlg = dialog.objectCast<DialogButtonholeRow>();
    SCASSERT(not dlg.isNull())

    VToolButtonholeRow *tool = Create(0,
                                      dlg->getMode(),
                                      dlg->getFirstPointId(),
                                      dlg->getSecondPointId(),
                                      dlg->getCurveId(),
                                      dlg->getStartFrom(),
                                      dlg->getSpacingMode(),
                                      dlg->getFormulaCount(),
                                      dlg->getFormulaSpacing(),
                                      dlg->getDistMode(),
                                      dlg->getFormulaTopOffset(),
                                      dlg->getFormulaBottomOffset(),
                                      dlg->getFormulaSize(),
                                      dlg->getFormulaAngle(),
                                      dlg->getFormulaOffsetFromPath(),
                                      scene, doc, data,
                                      Document::FullParse, Source::FromGui);
    if (tool != nullptr)
    {
        tool->m_dialog = dlg;
    }
    return tool;
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow *VToolButtonholeRow::Create(quint32 _id,
                                               PathMode mode,
                                               quint32 firstPointId, quint32 secondPointId, quint32 curveId,
                                               StartFrom startFrom, SpacingMode spacingMode,
                                               const QString &formulaCount, const QString &formulaSpacing,
                                               DistMode distMode,
                                               const QString &formulaTopOffset, const QString &formulaBottomOffset,
                                               const QString &formulaSize, const QString &formulaAngle,
                                               const QString &formulaOffsetFromPath,
                                               VMainGraphicsScene *scene, VAbstractPattern *doc, VContainer *data,
                                               const Document &parse, const Source &typeCreation)
{
    SCASSERT(scene != nullptr)
    SCASSERT(doc   != nullptr)
    SCASSERT(data  != nullptr)

    quint32 id = _id;
    if (typeCreation == Source::FromGui)
    {
        id = VContainer::getNextId();
    }
    else
    {
        VContainer::UpdateId(id);
        if (parse != Document::FullParse)
        {
            doc->UpdateToolData(id, data);
        }
    }

    if (parse == Document::FullParse)
    {
        VDrawTool::AddRecord(id, Tool::ButtonholeRow, doc);
        VToolButtonholeRow *tool = new VToolButtonholeRow(doc, data, id,
                                                          mode, firstPointId, secondPointId, curveId,
                                                          startFrom, spacingMode,
                                                          formulaCount, formulaSpacing,
                                                          distMode,
                                                          formulaTopOffset, formulaBottomOffset,
                                                          formulaSize, formulaAngle, formulaOffsetFromPath,
                                                          typeCreation);
        scene->addItem(tool);
        InitDrawToolConnections(scene, tool);
        VAbstractPattern::AddTool(id, tool);

        // Increment reference counts for referenced geometric objects
        if (mode == Straight)
        {
            const auto p1 = data->GetGObject(firstPointId);
            const auto p2 = data->GetGObject(secondPointId);
            doc->IncrementReferens(p1->getIdTool());
            doc->IncrementReferens(p2->getIdTool());
        }
        else
        {
            const auto curve = data->GetGObject(curveId);
            doc->IncrementReferens(curve->getIdTool());
        }
        return tool;
    }
    return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------
QString VToolButtonholeRow::getTagName() const
{
    return VAbstractPattern::TagLine;
}

//---------------------------------------------------------------------------------------------------------------------
QRectF VToolButtonholeRow::boundingRect() const
{
    if (m_dirty)
    {
        RebuildSegments();
    }
    return m_boundingRect;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (m_dirty)
    {
        RebuildSegments();
    }

    if (m_segments.isEmpty())
    {
        return;
    }

    // Cosmetic pen — consistent width at all zoom levels
    QPen pen(Qt::black, 0, Qt::SolidLine);
    pen.setCosmetic(true);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);

    for (const ButtonholeSegment &seg : m_segments)
    {
        DrawSlit(painter, seg);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::DrawSlit(QPainter *painter, const ButtonholeSegment &seg) const
{
    // Main slit line
    painter->drawLine(seg.start, seg.end);

    // Bar marks at each end — perpendicular to slit, BarFraction of slit length
    const qreal slitLen = QLineF(seg.start, seg.end).length();
    const qreal barHalf = slitLen * BarFraction;

    // Slit direction unit vector
    const qreal slitRad = qDegreesToRadians(seg.slitAngle);
    const QPointF slitDir(qCos(slitRad), -qSin(slitRad)); // Qt y-axis is inverted

    // Bar direction: perpendicular to slit
    const QPointF barDir(-slitDir.y(), slitDir.x());

    // Draw bar at start
    painter->drawLine(seg.start - barDir * barHalf, seg.start + barDir * barHalf);

    // Draw bar at end
    painter->drawLine(seg.end - barDir * barHalf, seg.end + barDir * barHalf);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::RebuildSegments() const
{
    m_segments.clear();
    m_boundingRect = QRectF();

    VContainer *data = const_cast<VContainer *>(getData());

    // --- Evaluate all formula parameters ---
    QString fCount       = m_formulaCount;
    QString fSpacing     = m_formulaSpacing;
    QString fTopOffset   = m_formulaTopOffset;
    QString fBottomOffset= m_formulaBottomOffset;
    QString fSize        = m_formulaSize;
    QString fAngle       = m_formulaAngle;
    QString fNormalOffset= m_formulaOffsetFromPath;

    // Angles and counts are dimensionless; lengths need toPixel conversion
    const int    count        = qMax(1, qRound(CheckFormula(m_id, fCount, data)));
    const qreal  spacingPx    = qApp->toPixel(CheckFormula(m_id, fSpacing, data));
    const qreal  topOffPx     = qApp->toPixel(CheckFormula(m_id, fTopOffset, data));
    const qreal  botOffPx     = qApp->toPixel(CheckFormula(m_id, fBottomOffset, data));
    const qreal  sizePx       = qApp->toPixel(CheckFormula(m_id, fSize, data));
    const qreal  angleDeg     = CheckFormula(m_id, fAngle, data);
    const qreal  normalOffPx  = qApp->toPixel(CheckFormula(m_id, fNormalOffset, data));

    if (sizePx <= 0)
    {
        return;
    }

    // --- Build path (straight or curve) ---
    QVector<QPointF> pathPoints;

    if (m_mode == Straight)
    {
        const QSharedPointer<VPointF> p1 = data->GeometricObject<VPointF>(m_firstPointId);
        const QSharedPointer<VPointF> p2 = data->GeometricObject<VPointF>(m_secondPointId);
        pathPoints << static_cast<QPointF>(*p1) << static_cast<QPointF>(*p2);
    }
    else
    {
        const QSharedPointer<VAbstractCurve> curve = data->GeometricObject<VAbstractCurve>(m_curveId);
        pathPoints = curve->getPoints();
    }

    if (pathPoints.size() < 2)
    {
        return;
    }

    const qreal pathLen = VAbstractCurve::PathLength(pathPoints);
    if (pathLen <= 0)
    {
        return;
    }

    // --- Compute usable length and positions ---
    qreal topOff = topOffPx;
    qreal botOff = botOffPx;
    int   n      = count;
    qreal spacing;

    if (m_distMode == Centered)
    {
        // Ignore stored offsets; derive from count and spacing
        if (m_spacingMode == ByCount)
        {
            spacing = (n > 1) ? pathLen / (n - 1) : pathLen;
            topOff  = (pathLen - spacing * (n - 1)) / 2.0;
            botOff  = topOff;
        }
        else // BySpacing
        {
            spacing = spacingPx;
            if (spacing <= 0)
            {
                return;
            }
            n      = (spacing > 0) ? qFloor(pathLen / spacing) + 1 : 1;
            topOff = (pathLen - spacing * (n - 1)) / 2.0;
            botOff = topOff;
        }
    }
    else // EdgeOffsets
    {
        const qreal usable = pathLen - topOff - botOff;
        if (usable <= 0)
        {
            return;
        }
        if (m_spacingMode == ByCount)
        {
            spacing = (n > 1) ? usable / (n - 1) : usable;
        }
        else // BySpacing
        {
            spacing = spacingPx;
            if (spacing <= 0)
            {
                return;
            }
            n = qFloor(usable / spacing) + 1;
        }
    }

    // --- Place buttonholes using fraction-based positions to avoid float accumulation ---
    const qreal usableLen = (n > 1) ? (pathLen - topOff - botOff) : 0.0;

    m_segments.reserve(n);

    for (int i = 0; i < n; ++i)
    {
        qreal d;
        if (n == 1)
        {
            // Single hole at midpoint of usable region
            d = topOff + usableLen / 2.0;
        }
        else
        {
            d = topOff + (static_cast<qreal>(i) / (n - 1)) * usableLen;
        }
        d = qBound(0.0, d, pathLen);

        // Reverse traversal if startFrom == FromEnd
        const qreal queryD = (m_startFrom == FromEnd) ? (pathLen - d) : d;

        QPointF center    = VAbstractCurve::PointAtLength(pathPoints, queryD);
        qreal   tangAngle = VAbstractCurve::AngleAtLength(pathPoints, queryD);

        // Normalise tangent when traversing in reverse so slit orientation is unchanged
        if (m_startFrom == FromEnd)
        {
            tangAngle += 180.0;
        }

        const qreal slitAngle = tangAngle + angleDeg;

        // Apply perpendicular offset (positive = left normal = tangent + 90°)
        if (!qFuzzyIsNull(normalOffPx))
        {
            const qreal normalRad = qDegreesToRadians(tangAngle + 90.0);
            center += QPointF(normalOffPx * qCos(normalRad),
                              -normalOffPx * qSin(normalRad));
        }

        // Slit endpoints: center ± halfSize along slitAngle
        const qreal halfSize = sizePx / 2.0;
        const qreal slitRad  = qDegreesToRadians(slitAngle);
        const QPointF slitDir(qCos(slitRad), -qSin(slitRad));

        ButtonholeSegment seg;
        seg.center       = center;
        seg.start        = center - slitDir * halfSize;
        seg.end          = center + slitDir * halfSize;
        seg.tangentAngle = tangAngle;
        seg.slitAngle    = slitAngle;
        m_segments.append(seg);
    }

    // Update bounding rect from all segment endpoints plus bar marks
    if (!m_segments.isEmpty())
    {
        const qreal margin = sizePx * BarFraction + 2.0;
        QRectF bbox;
        for (const ButtonholeSegment &s : m_segments)
        {
            bbox = bbox.united(QRectF(s.start, s.end).normalized());
            bbox = bbox.united(QRectF(s.center, s.center).normalized());
        }
        m_boundingRect = bbox.adjusted(-margin, -margin, margin, margin);
    }

    m_dirty = false;
}

//---------------------------------------------------------------------------------------------------------------------
const QVector<ButtonholeSegment> &VToolButtonholeRow::getSegments() const
{
    if (m_dirty)
    {
        RebuildSegments();
    }
    return m_segments;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::ShowVisualization(bool show)
{
    Q_UNUSED(show)
    // Visualization wired in when dialog is implemented
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::GroupVisibility(quint32 object, bool visible)
{
    Q_UNUSED(object)
    setVisible(visible);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::FullUpdateFromFile()
{
    ReadAttributes();
    m_dirty = true;
    prepareGeometryChange();
    update();
    SetVisualization();
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::ShowTool(quint32 id, bool enable)
{
    ShowItem(this, id, enable);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::Disable(bool disable, const QString &draftBlockName)
{
    const bool enabled = !CorrectDisable(disable, draftBlockName);
    setEnabled(enabled);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::AllowHover(bool enabled)
{
    setAcceptHoverEvents(enabled);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::AllowSelecting(bool enabled)
{
    setFlag(QGraphicsItem::ItemIsSelectable, enabled);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::showContextMenu(QGraphicsSceneContextMenuEvent *event, quint32 id)
{
    Q_UNUSED(id)
    try
    {
        ContextMenu<DialogButtonholeRow>(event);
    }
    catch(const VExceptionToolWasDeleted &error)
    {
        Q_UNUSED(error)
        return;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    showContextMenu(event);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::AddToFile()
{
    QDomElement domElement = doc->createElement(getTagName());
    QSharedPointer<VGObject> obj = QSharedPointer<VGObject>();
    SaveOptions(domElement, obj);
    AddToCalculation(domElement);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
    setToolTip(makeToolTip());
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::RemoveReferens()
{
    if (m_mode == Straight)
    {
        const auto p1 = VAbstractTool::data.GetGObject(m_firstPointId);
        const auto p2 = VAbstractTool::data.GetGObject(m_secondPointId);
        doc->DecrementReferens(p1->getIdTool());
        doc->DecrementReferens(p2->getIdTool());
    }
    else
    {
        const auto curve = VAbstractTool::data.GetGObject(m_curveId);
        doc->DecrementReferens(curve->getIdTool());
    }
}

//---------------------------------------------------------------------------------------------------------------------
QVariant VToolButtonholeRow::itemChange(QGraphicsItem::GraphicsItemChange change, const QVariant &value)
{
    if (change == QGraphicsItem::ItemSelectedChange)
    {
        emit ChangedToolSelection(value.toBool(), m_id, m_id);
    }
    return QGraphicsItem::itemChange(change, value);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::keyReleaseEvent(QKeyEvent *event)
{
    switch (event->key())
    {
        case Qt::Key_Delete:
            try
            {
                deleteTool();
            }
            catch(const VExceptionToolWasDeleted &error)
            {
                Q_UNUSED(error)
                return;
            }
            break;
        default:
            break;
    }
    QGraphicsItem::keyReleaseEvent(event);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::SaveDialog(QDomElement &domElement)
{
    SCASSERT(not m_dialog.isNull())
    QSharedPointer<DialogButtonholeRow> dlg = m_dialog.objectCast<DialogButtonholeRow>();
    SCASSERT(not dlg.isNull())

    doc->SetAttribute(domElement, AttrBHMode,           dlg->getMode() == Straight ? ValStraight : ValCurve);
    doc->SetAttribute(domElement, AttrFirstPoint,       QString::number(dlg->getFirstPointId()));
    doc->SetAttribute(domElement, AttrSecondPoint,      QString::number(dlg->getSecondPointId()));
    doc->SetAttribute(domElement, AttrCurve,            QString::number(dlg->getCurveId()));
    doc->SetAttribute(domElement, AttrBHStartFrom,      dlg->getStartFrom() == FromStart ? ValFromStart : ValFromEnd);
    doc->SetAttribute(domElement, AttrBHSpacingMode,    dlg->getSpacingMode() == ByCount ? ValByCount : ValBySpacing);
    doc->SetAttribute(domElement, AttrBHCount,          dlg->getFormulaCount());
    doc->SetAttribute(domElement, AttrBHSpacing,        dlg->getFormulaSpacing());
    doc->SetAttribute(domElement, AttrBHDistMode,       dlg->getDistMode() == EdgeOffsets ? ValEdgeOffsets : ValCentered);
    doc->SetAttribute(domElement, AttrBHTopOffset,      dlg->getFormulaTopOffset());
    doc->SetAttribute(domElement, AttrBHBottomOffset,   dlg->getFormulaBottomOffset());
    doc->SetAttribute(domElement, AttrBHSize,           dlg->getFormulaSize());
    doc->SetAttribute(domElement, AttrBHAngle,          dlg->getFormulaAngle());
    doc->SetAttribute(domElement, AttrBHOffsetFromPath, dlg->getFormulaOffsetFromPath());
    doc->SetAttribute(domElement, AttrBHSubtype,        ValSubtypeSlit);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::SaveOptions(QDomElement &tag, QSharedPointer<VGObject> &obj)
{
    VDrawTool::SaveOptions(tag, obj);

    doc->SetAttribute(tag, AttrType,              ToolType);
    doc->SetAttribute(tag, AttrBHSubtype,         ValSubtypeSlit);
    doc->SetAttribute(tag, AttrBHMode,            m_mode == Straight ? ValStraight : ValCurve);
    doc->SetAttribute(tag, AttrFirstPoint,        m_firstPointId);
    doc->SetAttribute(tag, AttrSecondPoint,       m_secondPointId);
    doc->SetAttribute(tag, AttrCurve,             m_curveId);
    doc->SetAttribute(tag, AttrBHStartFrom,       m_startFrom == FromStart ? ValFromStart : ValFromEnd);
    doc->SetAttribute(tag, AttrBHSpacingMode,     m_spacingMode == ByCount ? ValByCount : ValBySpacing);
    doc->SetAttribute(tag, AttrBHCount,           m_formulaCount);
    doc->SetAttribute(tag, AttrBHSpacing,         m_formulaSpacing);
    doc->SetAttribute(tag, AttrBHDistMode,        m_distMode == EdgeOffsets ? ValEdgeOffsets : ValCentered);
    doc->SetAttribute(tag, AttrBHTopOffset,       m_formulaTopOffset);
    doc->SetAttribute(tag, AttrBHBottomOffset,    m_formulaBottomOffset);
    doc->SetAttribute(tag, AttrBHSize,            m_formulaSize);
    doc->SetAttribute(tag, AttrBHAngle,           m_formulaAngle);
    doc->SetAttribute(tag, AttrBHOffsetFromPath,  m_formulaOffsetFromPath);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::ReadToolAttributes(const QDomElement &domElement)
{
    const QString modeStr = doc->GetParametrString(domElement, AttrBHMode, ValStraight);
    m_mode = (modeStr == ValCurve) ? Curve : Straight;

    m_firstPointId  = doc->GetParametrUInt(domElement, AttrFirstPoint,  NULL_ID_STR);
    m_secondPointId = doc->GetParametrUInt(domElement, AttrSecondPoint, NULL_ID_STR);
    m_curveId       = doc->GetParametrUInt(domElement, AttrCurve,       NULL_ID_STR);

    const QString sfStr = doc->GetParametrString(domElement, AttrBHStartFrom, ValFromStart);
    m_startFrom = (sfStr == ValFromEnd) ? FromEnd : FromStart;

    const QString smStr = doc->GetParametrString(domElement, AttrBHSpacingMode, ValByCount);
    m_spacingMode = (smStr == ValBySpacing) ? BySpacing : ByCount;

    m_formulaCount         = doc->GetParametrString(domElement, AttrBHCount,          QStringLiteral("5"));
    m_formulaSpacing       = doc->GetParametrString(domElement, AttrBHSpacing,        QStringLiteral("0"));
    m_formulaTopOffset     = doc->GetParametrString(domElement, AttrBHTopOffset,      QStringLiteral("0"));
    m_formulaBottomOffset  = doc->GetParametrString(domElement, AttrBHBottomOffset,   QStringLiteral("0"));
    m_formulaSize          = doc->GetParametrString(domElement, AttrBHSize,           QStringLiteral("10"));
    m_formulaAngle         = doc->GetParametrString(domElement, AttrBHAngle,          QStringLiteral("90"));
    m_formulaOffsetFromPath= doc->GetParametrString(domElement, AttrBHOffsetFromPath, QStringLiteral("0"));

    const QString dmStr = doc->GetParametrString(domElement, AttrBHDistMode, ValEdgeOffsets);
    m_distMode = (dmStr == ValCentered) ? Centered : EdgeOffsets;

    m_dirty = true;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolButtonholeRow::SetVisualization()
{
    // Wired in when visualization class is implemented
}

//---------------------------------------------------------------------------------------------------------------------
QString VToolButtonholeRow::makeToolTip() const
{
    if (m_dirty)
    {
        RebuildSegments();
    }

    QString modeStr = (m_mode == Straight) ? tr("straight") : tr("curve");
    return QString("<table style=\"font-size:11pt; font-weight:600\">"
                   "<tr><td><b>%1:</b> %2</td></tr>"
                   "<tr><td><b>%3:</b> %4</td></tr>"
                   "</table>")
           .arg(tr("Buttonhole row"))
           .arg(modeStr)
           .arg(tr("Count"))
           .arg(m_segments.size());
}
