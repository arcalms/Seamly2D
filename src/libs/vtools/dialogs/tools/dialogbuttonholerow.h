//-----------------------------------------------------------------------------
//  @file   dialogbuttonholerow.h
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

#ifndef DIALOGBUTTONHOLEROW_H
#define DIALOGBUTTONHOLEROW_H

#include <QObject>
#include <QString>
#include <QtGlobal>

#include "dialogtool.h"
#include "../../tools/drawTools/vtoolbuttonholerow.h"

namespace Ui { class DialogButtonholeRow; }

class DialogButtonholeRow : public DialogTool
{
    Q_OBJECT
public:
    explicit DialogButtonholeRow(const VContainer *data, const quint32 &toolId,
                                 QWidget *parent = nullptr);
    virtual ~DialogButtonholeRow() override;

    // Path mode
    VToolButtonholeRow::PathMode    getMode()         const;
    void setMode(VToolButtonholeRow::PathMode value);

    quint32 getFirstPointId()  const;
    void    setFirstPointId(quint32 value);

    quint32 getSecondPointId() const;
    void    setSecondPointId(quint32 value);

    quint32 getCurveId()       const;
    void    setCurveId(quint32 value);

    VToolButtonholeRow::StartFrom   getStartFrom()    const;
    void setStartFrom(VToolButtonholeRow::StartFrom value);

    // Spacing
    VToolButtonholeRow::SpacingMode getSpacingMode()  const;
    void setSpacingMode(VToolButtonholeRow::SpacingMode value);

    QString getFormulaCount()        const;
    void    setFormulaCount(const QString &value);

    QString getFormulaSpacing()      const;
    void    setFormulaSpacing(const QString &value);

    // Distribution
    VToolButtonholeRow::DistMode    getDistMode()     const;
    void setDistMode(VToolButtonholeRow::DistMode value);

    QString getFormulaTopOffset()    const;
    void    setFormulaTopOffset(const QString &value);

    QString getFormulaBottomOffset() const;
    void    setFormulaBottomOffset(const QString &value);

    // Buttonhole geometry
    QString getFormulaSize()         const;
    void    setFormulaSize(const QString &value);

    QString getFormulaAngle()        const;
    void    setFormulaAngle(const QString &value);

    QString getFormulaOffsetFromPath() const;
    void    setFormulaOffsetFromPath(const QString &value);

    virtual void ShowDialog(bool click) override;

public slots:
    virtual void ChosenObject(quint32 id, const SceneObject &type) override;

    void onModeChanged();
    void onSpacingModeChanged();
    void onDistModeChanged();
    void onAnglePresetChanged(int index);

    void evalCount();
    void evalSpacing();
    void evalTopOffset();
    void evalBottomOffset();
    void evalSize();
    void evalAngle();
    void evalOffsetFromPath();

    void fxCount();
    void fxSpacing();
    void fxTopOffset();
    void fxBottomOffset();
    void fxSize();
    void fxAngle();
    void fxOffsetFromPath();

protected:
    virtual void CheckState() override;
    virtual void ShowVisualization() override;
    virtual void SaveData() override;

private:
    Q_DISABLE_COPY(DialogButtonholeRow)

    Ui::DialogButtonholeRow *ui;

    bool m_flagCount;
    bool m_flagSpacing;
    bool m_flagTopOffset;
    bool m_flagBottomOffset;
    bool m_flagSize;
    bool m_flagAngle;
    bool m_flagOffsetFromPath;

    void updatePathWidgets();
    void updateSpacingWidgets();
    void updateDistWidgets();
    void updateComputedLabels();
    void openFormulaEditor(QLineEdit *lineEdit, const QString &title,
                           const QString &postfix, bool &flag, QLabel *resultLabel);
};

#endif // DIALOGBUTTONHOLEROW_H
