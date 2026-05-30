// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "pathinfo.h"

#include "resourcelocator.h"

const QString PathInfo::whiteIconPath()
{
    return ResourceLocator::whiteIconDir();
}

const QString PathInfo::blackIconPath()
{
    return ResourceLocator::blackIconDir();
}

QStringList PathInfo::translationsPaths()
{
    return ResourceLocator::translationsPaths();
}
