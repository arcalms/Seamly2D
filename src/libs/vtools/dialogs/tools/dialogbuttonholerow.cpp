//-----------------------------------------------------------------------------
//  @file   dialogbuttonholerow.cpp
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

#include "dialogbuttonholerow.h"
#include "ui_dialogbuttonholerow.h"

#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QRadioButton>

#include "../support/edit_formula_dialog.h"
#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vcommonsettings.h"
#include "../vpatterndb/vtranslatevars.h"

//---------------------------------------------------------------------------------------------------------------------
DialogButtonholeRow::DialogButtonholeRow(const VContainer *data, const quint32 &toolId, QWidget *parent)
    : DialogTool(data, toolId, parent)
    , ui(new Ui::DialogButtonholeRow)
    , m_flagCount(false)
    , m_flagSpacing(true)        // ByCount is default so spacing formula not required
    , m_flagTopOffset(false)
    , m_flagBottomOffset(false)
    , m_flagSize(false)
    , m_flagAngle(false)
    , m_flagOffsetFromPath(false)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowIcon(QIcon(":/toolicon/32x32/buttonhole_row.png"));
    setDialogPosition();

    initializeOkCancelApply(ui);
    initializeFormulaUi(ui);

    // Populate point and curve combos
    fillComboBoxPoints(ui->firstPoint_ComboBox);
    fillComboBoxPoints(ui->secondPoint_ComboBox);
    fillComboBoxCurves(ui->curve_ComboBox);

    // Angle preset combo
    ui->anglePreset_ComboBox->addItem(tr("Perpendicular (90°)"), QVariant(QStringLiteral("90")));
    ui->anglePreset_ComboBox->addItem(tr("Parallel (0°)"),       QVariant(QStringLiteral("0")));
    ui->anglePreset_ComboBox->addItem(tr("Custom"),              QVariant(QString()));

    // Mode radio buttons
    connect(ui->straight_RadioButton, &QRadioButton::toggled, this, &DialogButtonholeRow::onModeChanged);
    connect(ui->curve_RadioButton,    &QRadioButton::toggled, this, &DialogButtonholeRow::onModeChanged);

    // Start from radio buttons
    // (no special logic needed beyond reading state)

    // Spacing mode
    connect(ui->byCount_RadioButton,   &QRadioButton::toggled, this, &DialogButtonholeRow::onSpacingModeChanged);
    connect(ui->bySpacing_RadioButton, &QRadioButton::toggled, this, &DialogButtonholeRow::onSpacingModeChanged);

    // Distribution mode
    connect(ui->edgeOffsets_RadioButton, &QRadioButton::toggled, this, &DialogButtonholeRow::onDistModeChanged);
    connect(ui->centered_RadioButton,    &QRadioButton::toggled, this, &DialogButtonholeRow::onDistModeChanged);

    // Angle preset
    connect(ui->anglePreset_ComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DialogButtonholeRow::onAnglePresetChanged);

    // Formula eval on text change
    connect(ui->count_LineEdit,         &QLineEdit::textChanged, this, &DialogButtonholeRow::evalCount);
    connect(ui->spacing_LineEdit,       &QLineEdit::textChanged, this, &DialogButtonholeRow::evalSpacing);
    connect(ui->topOffset_LineEdit,     &QLineEdit::textChanged, this, &DialogButtonholeRow::evalTopOffset);
    connect(ui->bottomOffset_LineEdit,  &QLineEdit::textChanged, this, &DialogButtonholeRow::evalBottomOffset);
    connect(ui->size_LineEdit,          &QLineEdit::textChanged, this, &DialogButtonholeRow::evalSize);
    connect(ui->angle_LineEdit,         &QLineEdit::textChanged, this, &DialogButtonholeRow::evalAngle);
    connect(ui->offsetFromPath_LineEdit,&QLineEdit::textChanged, this, &DialogButtonholeRow::evalOffsetFromPath);

    // FX buttons
    connect(ui->fxCount_ToolButton,          &QToolButton::clicked, this, &DialogButtonholeRow::fxCount);
    connect(ui->fxSpacing_ToolButton,        &QToolButton::clicked, this, &DialogButtonholeRow::fxSpacing);
    connect(ui->fxTopOffset_ToolButton,      &QToolButton::clicked, this, &DialogButtonholeRow::fxTopOffset);
    connect(ui->fxBottomOffset_ToolButton,   &QToolButton::clicked, this, &DialogButtonholeRow::fxBottomOffset);
    connect(ui->fxSize_ToolButton,           &QToolButton::clicked, this, &DialogButtonholeRow::fxSize);
    connect(ui->fxAngle_ToolButton,          &QToolButton::clicked, this, &DialogButtonholeRow::fxAngle);
    connect(ui->fxOffsetFromPath_ToolButton, &QToolButton::clicked, this, &DialogButtonholeRow::fxOffsetFromPath);

    // Set defaults
    ui->straight_RadioButton->setChecked(true);
    ui->byCount_RadioButton->setChecked(true);
    ui->edgeOffsets_RadioButton->setChecked(true);
    ui->fromStart_RadioButton->setChecked(true);
    ui->count_LineEdit->setText(QStringLiteral("5"));
    ui->spacing_LineEdit->setText(QStringLiteral("0"));
    ui->topOffset_LineEdit->setText(QStringLiteral("0"));
    ui->bottomOffset_LineEdit->setText(QStringLiteral("0"));
    ui->size_LineEdit->setText(QStringLiteral("10"));
    ui->angle_LineEdit->setText(QStringLiteral("90"));
    ui->offsetFromPath_LineEdit->setText(QStringLiteral("0"));

    updatePathWidgets();
    updateSpacingWidgets();
    updateDistWidgets();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
DialogButtonholeRow::~DialogButtonholeRow()
{
    delete ui;
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow::PathMode DialogButtonholeRow::getMode() const
{
    return ui->curve_RadioButton->isChecked()
           ? VToolButtonholeRow::Curve
           : VToolButtonholeRow::Straight;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setMode(VToolButtonholeRow::PathMode value)
{
    if (value == VToolButtonholeRow::Curve)
    {
        ui->curve_RadioButton->setChecked(true);
    }
    else
    {
        ui->straight_RadioButton->setChecked(true);
    }
    updatePathWidgets();
}

//---------------------------------------------------------------------------------------------------------------------
quint32 DialogButtonholeRow::getFirstPointId() const
{
    return getCurrentObjectId(ui->firstPoint_ComboBox);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFirstPointId(quint32 value)
{
    setCurrentPointId(ui->firstPoint_ComboBox, value);
}

//---------------------------------------------------------------------------------------------------------------------
quint32 DialogButtonholeRow::getSecondPointId() const
{
    return getCurrentObjectId(ui->secondPoint_ComboBox);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setSecondPointId(quint32 value)
{
    setCurrentPointId(ui->secondPoint_ComboBox, value);
}

//---------------------------------------------------------------------------------------------------------------------
quint32 DialogButtonholeRow::getCurveId() const
{
    return getCurrentObjectId(ui->curve_ComboBox);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setCurveId(quint32 value)
{
    setCurrentCurveId(ui->curve_ComboBox, value);
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow::StartFrom DialogButtonholeRow::getStartFrom() const
{
    return ui->fromEnd_RadioButton->isChecked()
           ? VToolButtonholeRow::FromEnd
           : VToolButtonholeRow::FromStart;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setStartFrom(VToolButtonholeRow::StartFrom value)
{
    if (value == VToolButtonholeRow::FromEnd)
    {
        ui->fromEnd_RadioButton->setChecked(true);
    }
    else
    {
        ui->fromStart_RadioButton->setChecked(true);
    }
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow::SpacingMode DialogButtonholeRow::getSpacingMode() const
{
    return ui->bySpacing_RadioButton->isChecked()
           ? VToolButtonholeRow::BySpacing
           : VToolButtonholeRow::ByCount;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setSpacingMode(VToolButtonholeRow::SpacingMode value)
{
    if (value == VToolButtonholeRow::BySpacing)
    {
        ui->bySpacing_RadioButton->setChecked(true);
    }
    else
    {
        ui->byCount_RadioButton->setChecked(true);
    }
    updateSpacingWidgets();
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaCount() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->count_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaCount(const QString &value)
{
    ui->count_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaSpacing() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->spacing_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaSpacing(const QString &value)
{
    ui->spacing_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
VToolButtonholeRow::DistMode DialogButtonholeRow::getDistMode() const
{
    return ui->centered_RadioButton->isChecked()
           ? VToolButtonholeRow::Centered
           : VToolButtonholeRow::EdgeOffsets;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setDistMode(VToolButtonholeRow::DistMode value)
{
    if (value == VToolButtonholeRow::Centered)
    {
        ui->centered_RadioButton->setChecked(true);
    }
    else
    {
        ui->edgeOffsets_RadioButton->setChecked(true);
    }
    updateDistWidgets();
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaTopOffset() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->topOffset_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaTopOffset(const QString &value)
{
    ui->topOffset_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaBottomOffset() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->bottomOffset_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaBottomOffset(const QString &value)
{
    ui->bottomOffset_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaSize() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->size_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaSize(const QString &value)
{
    ui->size_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaAngle() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->angle_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaAngle(const QString &value)
{
    ui->angle_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
    // Try to match a preset
    const QString internal = qApp->translateVariables()->TryFormulaFromUser(
                                 value, qApp->Settings()->getOsSeparator());
    for (int i = 0; i < ui->anglePreset_ComboBox->count() - 1; ++i)
    {
        if (ui->anglePreset_ComboBox->itemData(i).toString() == internal)
        {
            ui->anglePreset_ComboBox->setCurrentIndex(i);
            return;
        }
    }
    // Custom
    ui->anglePreset_ComboBox->setCurrentIndex(ui->anglePreset_ComboBox->count() - 1);
}

//---------------------------------------------------------------------------------------------------------------------
QString DialogButtonholeRow::getFormulaOffsetFromPath() const
{
    return qApp->translateVariables()->TryFormulaFromUser(
               ui->offsetFromPath_LineEdit->text(), qApp->Settings()->getOsSeparator());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::setFormulaOffsetFromPath(const QString &value)
{
    ui->offsetFromPath_LineEdit->setText(
        qApp->translateVariables()->FormulaToUser(value, qApp->Settings()->getOsSeparator()));
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::ShowDialog(bool click)
{
    Q_UNUSED(click)
    if (!prepare)
    {
        prepare = true;
        emit ToolTip(QString());
        this->show();
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::ChosenObject(quint32 id, const SceneObject &type)
{
    Q_UNUSED(id)
    Q_UNUSED(type)
    // Parameters are chosen via dropdowns; canvas clicks just trigger ShowDialog
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::onModeChanged()
{
    updatePathWidgets();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::onSpacingModeChanged()
{
    updateSpacingWidgets();
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::onDistModeChanged()
{
    updateDistWidgets();
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::onAnglePresetChanged(int index)
{
    const QVariant preset = ui->anglePreset_ComboBox->itemData(index);
    if (!preset.isNull() && !preset.toString().isEmpty())
    {
        ui->angle_LineEdit->setText(preset.toString());
    }
    // Custom index — leave angle_LineEdit as-is
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalCount()
{
    Eval(ui->count_LineEdit->text(), m_flagCount,
         ui->countResult_Label, QString(), false);
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalSpacing()
{
    const QString postfix = UnitsToStr(qApp->patternUnit(), true);
    Eval(ui->spacing_LineEdit->text(), m_flagSpacing,
         ui->spacingResult_Label, postfix, false);
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalTopOffset()
{
    const QString postfix = UnitsToStr(qApp->patternUnit(), true);
    Eval(ui->topOffset_LineEdit->text(), m_flagTopOffset,
         ui->topOffsetResult_Label, postfix, false);
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalBottomOffset()
{
    const QString postfix = UnitsToStr(qApp->patternUnit(), true);
    Eval(ui->bottomOffset_LineEdit->text(), m_flagBottomOffset,
         ui->bottomOffsetResult_Label, postfix, false);
    updateComputedLabels();
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalSize()
{
    const QString postfix = UnitsToStr(qApp->patternUnit(), true);
    Eval(ui->size_LineEdit->text(), m_flagSize,
         ui->sizeResult_Label, postfix, false);
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalAngle()
{
    Eval(ui->angle_LineEdit->text(), m_flagAngle,
         ui->angleResult_Label, degreeSymbol, false);
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::evalOffsetFromPath()
{
    const QString postfix = UnitsToStr(qApp->patternUnit(), true);
    Eval(ui->offsetFromPath_LineEdit->text(), m_flagOffsetFromPath,
         ui->offsetFromPathResult_Label, postfix, false);
    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxCount()
{
    openFormulaEditor(ui->count_LineEdit, tr("Edit count formula"),
                      QString(), m_flagCount, ui->countResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxSpacing()
{
    openFormulaEditor(ui->spacing_LineEdit, tr("Edit spacing formula"),
                      UnitsToStr(qApp->patternUnit(), true), m_flagSpacing, ui->spacingResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxTopOffset()
{
    openFormulaEditor(ui->topOffset_LineEdit, tr("Edit top offset formula"),
                      UnitsToStr(qApp->patternUnit(), true), m_flagTopOffset, ui->topOffsetResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxBottomOffset()
{
    openFormulaEditor(ui->bottomOffset_LineEdit, tr("Edit bottom offset formula"),
                      UnitsToStr(qApp->patternUnit(), true), m_flagBottomOffset, ui->bottomOffsetResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxSize()
{
    openFormulaEditor(ui->size_LineEdit, tr("Edit size formula"),
                      UnitsToStr(qApp->patternUnit(), true), m_flagSize, ui->sizeResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxAngle()
{
    openFormulaEditor(ui->angle_LineEdit, tr("Edit angle formula"),
                      degreeSymbol, m_flagAngle, ui->angleResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::fxOffsetFromPath()
{
    openFormulaEditor(ui->offsetFromPath_LineEdit, tr("Edit offset from path formula"),
                      UnitsToStr(qApp->patternUnit(), true), m_flagOffsetFromPath,
                      ui->offsetFromPathResult_Label);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::CheckState()
{
    SCASSERT(ok_Button != nullptr)

    bool valid = m_flagCount && m_flagTopOffset && m_flagSize && m_flagAngle && m_flagOffsetFromPath;

    if (getSpacingMode() == VToolButtonholeRow::BySpacing)
    {
        valid = valid && m_flagSpacing;
    }
    if (getDistMode() == VToolButtonholeRow::EdgeOffsets)
    {
        valid = valid && m_flagBottomOffset;
    }

    ok_Button->setEnabled(valid);
    if (apply_Button != nullptr)
    {
        apply_Button->setEnabled(valid);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::ShowVisualization()
{
    // Visualization wired in when vis class is implemented
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::SaveData()
{
    // Values are read directly from widgets via getters — nothing to cache here
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::updatePathWidgets()
{
    const bool isStraight = ui->straight_RadioButton->isChecked();
    ui->straight_Widget->setVisible(isStraight);
    ui->curve_Widget->setVisible(!isStraight);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::updateSpacingWidgets()
{
    const bool bySpacing = ui->bySpacing_RadioButton->isChecked();
    ui->spacing_Widget->setVisible(bySpacing);
    ui->count_Widget->setVisible(!bySpacing);
    // When BySpacing the spacing flag must be valid; when ByCount it's irrelevant
    m_flagSpacing = !bySpacing || m_flagSpacing;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::updateDistWidgets()
{
    const bool edgeOffsets = ui->edgeOffsets_RadioButton->isChecked();
    ui->bottomOffset_Widget->setVisible(edgeOffsets);
    m_flagBottomOffset = !edgeOffsets || m_flagBottomOffset;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::updateComputedLabels()
{
    // Show usable length placeholder (actual computation happens in the tool)
    ui->usableLength_Label->setText(tr("Usable length: (calculated on placement)"));

    const bool bySpacing = ui->bySpacing_RadioButton->isChecked();
    if (bySpacing)
    {
        ui->computedValue_Label->setText(tr("Count: (calculated from spacing)"));
    }
    else
    {
        ui->computedValue_Label->setText(tr("Spacing: (calculated from count)"));
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogButtonholeRow::openFormulaEditor(QLineEdit *lineEdit, const QString &title,
                                            const QString &postfix, bool &flag, QLabel *resultLabel)
{
    EditFormulaDialog *dialog = new EditFormulaDialog(data, toolId, ToolDialog, this);
    dialog->setWindowTitle(title);
    const QString formula = qApp->translateVariables()->TryFormulaFromUser(
                                lineEdit->text(), qApp->Settings()->getOsSeparator());
    dialog->SetFormula(formula);
    dialog->setPostfix(postfix);
    if (dialog->exec() == QDialog::Accepted)
    {
        const QString result = qApp->translateVariables()->FormulaToUser(
                                   dialog->GetFormula(), qApp->Settings()->getOsSeparator());
        lineEdit->setText(result);
        Eval(result, flag, resultLabel, postfix, false);
        CheckState();
    }
    delete dialog;
}
