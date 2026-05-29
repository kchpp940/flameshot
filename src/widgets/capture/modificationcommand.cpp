// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "modificationcommand.h"

ModificationCommand::ModificationCommand(
  LayerModel* layerModel,
  const LayerModelSnapshot& afterSnapshot,
  const LayerModelSnapshot& beforeSnapshot)
  : m_layerModel(layerModel)
  , m_afterSnapshot(afterSnapshot)
  , m_beforeSnapshot(beforeSnapshot)
{}

void ModificationCommand::undo()
{
    m_layerModel->restoreSnapshot(m_beforeSnapshot);
}

void ModificationCommand::redo()
{
    m_layerModel->restoreSnapshot(m_afterSnapshot);
}
