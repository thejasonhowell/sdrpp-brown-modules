#define MODULE_ID "rds_plus"
#define DESCRIPTION "FM broadcast • RDS / RadioText Plus. Reset when changing stations."
#define IQ_RATE 228000
#define IQ_BW 200000
#define MIN_RATE 240000
#define Decoder BrownRadioText
#define Receiver BrownRadioTextReceiver
#include "rds-core.hpp"
#ifndef TEST
#include "../shared/module.hpp"
#endif
