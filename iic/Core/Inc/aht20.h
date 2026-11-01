/*
 * aht20.hh
 *
 *  Created on: 2026年10月9日
 *      Author: 35231
 */

#ifndef INC_AHT20_H_
#define INC_AHT20_H_

#include"i2c.h"

void AHT20_Init(void);
void AHT20_Read(float *Temperature, float *Humidity);
void AHT20_Measure(void);
void AHT20_Analysis(float *Temperature, float *Humidity);
void AHT20_Get(void);

#endif /* INC_AHT20_H_ */
