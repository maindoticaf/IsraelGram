// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "rpl/producer.h"

#include <QtCore/QString>

namespace AyuFeatures::Performance {

void Start();
void Refresh();

[[nodiscard]] bool Active();
[[nodiscard]] rpl::producer<bool> ActiveValue();
[[nodiscard]] rpl::producer<QString> StatusValue();

} // namespace AyuFeatures::Performance
