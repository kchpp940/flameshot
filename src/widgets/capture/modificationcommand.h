// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "layermodel.h"
#include <QUndoCommand>

class LayerModel;

class ModificationCommand : public QUndoCommand
{
public:
    ModificationCommand(LayerModel* layerModel,
                        const LayerModelSnapshot& afterSnapshot,
                        const LayerModelSnapshot& beforeSnapshot);

    virtual void undo() override;
    virtual void redo() override;

private:
    LayerModel* m_layerModel;
    LayerModelSnapshot m_afterSnapshot;
    LayerModelSnapshot m_beforeSnapshot;
};
