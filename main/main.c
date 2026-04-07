/*********************************************************************
 * INCLUDES
 */
#include <stdio.h>

#include "device.h"
#include "networks.h"

/*********************************************************************
 * @fn      app_main
 *
 * @brief   This is the main function in sirius 5s classic
 *
 * @param   none
 *
 * @return  none
 */
void app_main(void)
{
	int ret = Device_Initialize();
	if(ret == RET_OK)
	{
		Network_Initialize();
	}
}
