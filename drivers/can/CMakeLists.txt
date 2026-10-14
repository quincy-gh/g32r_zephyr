# Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_SOC_FAMILY_G32R5)
  target_sources_ifdef(CONFIG_CAN_G32R5 drivers__can PRIVATE can_g32r5.c)
  target_sources_ifdef(CONFIG_CAN_G32R5_FD drivers__can PRIVATE canfd_g32r5.c)
endif()
