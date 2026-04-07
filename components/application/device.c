/** @file device.c
 * @brief Device specific information.
 * @details device.c is a header file in a C/C++ project that defines the data structure and related functions
 *  for representing and manipulating a device. It contains declarations for functions such as device initialization,
 *  device configuration, and device deletion. The header file also includes a typedef for the device_t struct,
 *  which represents the device object. Additionally, it may contain definitions for constants related to device
 *  properties, as well as function prototypes for accessing and manipulating these properties.
 */

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_ota_ops.h"

#include "HA_log.h"
#include "HA_wdt.h"
#include "HA_nvs.h"
#include "HA_gpio.h"
#include "HA_fatfs.h"
#include "HA_utils.h"
#include "HA_indicator.h"
#include "HA_level_control.h"

#include "device.h"
#include "actions.h"
#include "endpoint.h"
#include "networks.h"
#include "status_code.h"
#include "device_config.h"
#include "json_composer.h"

#include "sirius_5s_classic.h"

#if FAN_REGULATOR_CALIBRATION
#include "regulator.h"
#include "HA_regulator.h"
#endif

/** @brief Tag for Log */
char DEVICE[] = "DEVICE";

/** @brief Task Handler to handle Device_State_Change_Monitor_Task. see Device_State_Change_Monitor_Task */
TaskHandle_t device_handle;
/** @brief Semaphore Handler to handle semaphore functionality */
SemaphoreHandle_t deviceSemaphore;
/** @brief Variable to access device configuration. see device_t */
device_t device = { 0 };

/** @fn void Device_Reboot(reboot_condition_t condition)
 *  @brief Device Reboot when required. (ESP32)
 *  @param condition is an enum.
 * 	@see reboot_condition_t
 *  @remark Function does not return anything.
 */
void Device_Reboot(reboot_condition_t condition)
{
	device.lastRebootState = condition;
	if((device.lastRebootState != DELETE_UNCONFIGURED_REBOOT) && (device.isRunnuingCalibration == false))
	{
		device_config_set(device);
	}
	HA_restart();
}

/**************************************************************************************************
 * @brief   Delete the device configurations.
 **************************************************************************************************/
void Device_Delete(void)
{
	vTaskDelay(5000 / portTICK_PERIOD_MS);		//This delay can be reduced
	HA_NVS_Erase_String((char*) SSID_STR);
	HA_NVS_Erase_String((char*) PSW_STR);
	device_config_delete();
#if ENERGY_CALIBRATION
	energy_calibration_config_delete();
#endif
#if FAN_REGULATOR_CALIBRATION
	HA_regulator_delete_fatfs();
#endif
	// delete aws cert
	Device_Reboot(DELETE_UNCONFIGURED_REBOOT);
}

/**************************************************************************************************
 * @brief   Report all endpoint and their states, if any.
 **************************************************************************************************/
void Device_Report_All_Endpoints(void)
{
	if(device.otaState == CALIBRATION_NONE)
	{
		for(int index = 0; index < 5; index++)
		{
			if((device.endpoint[index].numCapabilities > 1))
			{
				Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[POWER_STATE]); //report level
				if(device.endpoint[index].state[POWER_STATE].current)
					Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[LEVEL_STATE]); //report level
			}
			else
				Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[POWER_STATE]);

			vTaskDelay(100 / portTICK_PERIOD_MS);
		}
	}
}

/**************************************************************************************************
 * @brief   Handles all the OTA Scenarios
 **************************************************************************************************/
void Device_OTA_Event_Handler(device_ota_state_t ota_state, float firmwareVersion)
{
	switch(ota_state)
	{
		case DEVICE_OTA_STARTED:
		{
			HA_indicator_set_state(HA_DEVICE_OTA_UPDATE);
			device.isRunnuingOTA = true;
#if FAN_REGULATOR_CALIBRATION
			HA_regulator_enable_disable(HA_REGULATOR_DISABLE);
#endif
#if ENERGY_CALIBRATION
			Stop_Energy_Monitoring(0);
#endif
		}
		break;

		case DEVICE_OTA_FINISHED:
		{
			device.isRunnuingOTA = false;
			float currentFirmwareVersion;
			const esp_app_desc_t *app_info = esp_ota_get_app_description();
			currentFirmwareVersion = (float) atof(app_info->version);

			if(currentFirmwareVersion != firmwareVersion)
			{
				Device_Reboot(OTA_REBOOT);
			}
			else
			{
				if(device.networkState == DEVICE_ONLINE)
				{
					HA_indicator_set_state(HA_DEVICE_CONNECTED_TO_NETWORK);
				}
				else
				{
					HA_indicator_set_state(HA_DEVICE_CONNECTING_TO_NETWORK);
				}
#if FAN_REGULATOR_CALIBRATION
				HA_regulator_enable_disable(HA_REGULATOR_ENABLE);
#endif
#if ENERGY_CALIBRATION
			Start_Energy_Monitoring();
#endif
			}
		}
		break;

		case DEVICE_OTA_FAILED:
		{
			if(device.isRunnuingOTA)
			{
				device.isRunnuingOTA = false;
				if(device.networkState == DEVICE_ONLINE)
					HA_indicator_set_state(HA_DEVICE_CONNECTED_TO_NETWORK);
				else
					HA_indicator_set_state(HA_DEVICE_CONNECTING_TO_NETWORK);
#if FAN_REGULATOR_CALIBRATION
				HA_regulator_enable_disable(HA_REGULATOR_ENABLE);
#endif
#if ENERGY_CALIBRATION
				Start_Energy_Monitoring();
#endif
			}
		}
		break;
	}
}

/**************************************************************************************************
 * @brief   Replace the Endpoint Led Strip as per replace request
 **************************************************************************************************/
int Device_Remove_Replace(uint8_t endpointId, bool isConfigured)
{
	int ret = RET_OK;
	int index = Endpoint_Exist_Status(endpointId);
	if(index == RET_FAIL)
	{
		return RET_FAIL;
	}

	if((!device.isRunnuingOTA) && (!device.isRunnuingCalibration))
	{
		device.endpoint[index].isConfigured = isConfigured;

#if FAN_REGULATOR_CALIBRATION
		if(device.endpoint[index].id == ENDPOINT_61)
		{
			HA_regulator_delete_fatfs();
			device.endpoint[0].state[LEVEL_STATE].manual = 255;
		}
#endif

		if(device.endpoint[index].numStates > 1)
		{
			ret = Device_Level_Control(device.endpoint[index].id, 0, 0, SYSTEM_CONTROL);
		}
		else
		{
			ret = Device_Power_State_Control(device.endpoint[index].id, POWER_OFF, SYSTEM_CONTROL);
		}
		device_config_set(device);
	}

	Stop_Energy_Monitoring(endpointId);
	Reset_Delete_Energy_Calibration_Config();
	return ret;
}

/**
 * @fn void Device_Report(uint8_t state, int index, request_type_t request_type, request_action_t action)
 * @brief   Report for manual/system control
 *
 * @param[in] state The state for which report has to be sent.
 * @param[in] index The endpoint index for which report has to be sent.
 * @param[in] request_type The type of request.
 * @param[in] action The action for which the report has to be sent
 * @see request_type_t
 * @see request_action_t
 * @remark Function does not return anything.
 */
void Device_Report(uint8_t state, int index, request_type_t request_type, request_action_t action)
{
	switch(request_type)
	{
		case SYSTEM_CONTROL:
		break;

		case MANUAL_CONTROL:
		{
			// report on zigbee
			if(device.networkState == DEVICE_ONLINE)
			{
				if(action == LEVEL_CONTROL)
				{
					Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[LEVEL_STATE]);
				}
				else
				{
					if((device.endpoint[index].numCapabilities > 1) && state)
					{
						Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[POWER_STATE]); //report level
						Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[LEVEL_STATE]); //report level
					}
					else
					{
						Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[POWER_STATE]);
					}
				}
			}
		}
		break;

		case REGULATOR_CONTROL:
			if(device.networkState == DEVICE_ONLINE)
			{
				if(device.endpoint[index].state[POWER_STATE].previous != device.endpoint[index].state[POWER_STATE].current)
				{
					Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[POWER_STATE]); //report level
					Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[LEVEL_STATE]); //report level
				}
				else
					Action_Device_State_Change_Report(device.endpoint[index].id, device.endpoint[index].state[LEVEL_STATE]);
			}
		break;

		case AWS_CONTROL:
		{
			// report on zigbee
		}
		break;
	}
}

/**
 * @fn      Device_Level_Control
 * @brief   control the level of device.
 * @param   None
 * @return  status
 */
int Device_Level_Control(uint8_t endpointId, uint8_t level, uint8_t time, request_type_t request_type)
{
	int ret = RET_OK;
	int index = Endpoint_Exist_Status(endpointId);
	if(index == RET_FAIL)
	{
		return RET_FAIL;
	}

	xSemaphoreTakeRecursive(deviceSemaphore, portMAX_DELAY);
	if((!device.isRunnuingOTA) && (!device.isRunnuingCalibration))
	{
		switch(endpointId)
		{
			case ENDPOINT_61:
			{
				Endpoint_Control(&device.endpoint[index], LEVEL_STATE, level, time);
				Device_Report(level, 0, request_type, LEVEL_CONTROL);
			}
			break;

			case ENDPOINT_62:
			{
				Endpoint_Control(&device.endpoint[index], LEVEL_STATE, level, time);
				Device_Report(level, 0, request_type, LEVEL_CONTROL);
			}
			break;
		}

#if DEVICE_RESTORATION
		if(request_type != SYSTEM_CONTROL)
		{
			device.restoration.isdeviceStateStored = false;
		}
		device.restoration.timeOut = DEVICE_RESTORATION_TIMEOUT;
#endif /* DEVICE_RESTORATION */
	}
	xSemaphoreGiveRecursive(deviceSemaphore);
	return ret;
}

/**************************************************************************************************
 * @brief   control the state of device.
 **************************************************************************************************/
int Device_Power_State_Control(uint8_t endpointId, uint8_t state, request_type_t request_type)
{
	int ret = RET_OK;
	int index = Endpoint_Exist_Status(endpointId);
	if(index == RET_FAIL)
	{
		return RET_FAIL;
	}

	xSemaphoreTakeRecursive(deviceSemaphore, portMAX_DELAY);
	if((!device.isRunnuingOTA) && (!device.isRunnuingCalibration))
	{
		if((device.endpoint[index].numStates > 1) && (state == POWER_ON))
		{
			if((endpointId == ENDPOINT_61) && (device.endpoint[index].numCapabilities > 1) && (request_type == MANUAL_CONTROL))
			{
				device.endpoint[index].state[LEVEL_STATE].current = device.endpoint[index].state[LEVEL_STATE].manual;
				//Insted of level 0 with ON we are reporting OFF state as it cannot be managed on sdk side.
				if(!device.endpoint[index].state[LEVEL_STATE].manual)
					state = 0;
			}
			else if(device.endpoint[index].state[LEVEL_STATE].current == 0)
			{
				device.endpoint[index].state[LEVEL_STATE].current = 255;
			}
		}

		ret = Endpoint_Control(&device.endpoint[index], POWER_STATE, state, 0);
		if(ret != RET_OK)
		{
			return ret;
		}

		Device_Report(state, index, request_type, POWER_CONTROL);

#if DEVICE_RESTORATION
		if(request_type != SYSTEM_CONTROL)
		{
			device.restoration.isdeviceStateStored = false;
		}
		device.restoration.timeOut = DEVICE_RESTORATION_TIMEOUT;
#endif /* DEVICE_RESTORATION */
	}
	xSemaphoreGiveRecursive(deviceSemaphore);
	return ret;
}

/**************************************************************************************************
 * @brief   Restore Device States
 **************************************************************************************************/
void Device_State_Restore(void)
{
	for(int i = 0; i < device.numEndpoints; i++)
	{
		if(device.lastRebootState == DELETE_UNCONFIGURED_REBOOT)
		{
			Device_Power_State_Control(device.endpoint[i].id, device.endpoint[i].state[POWER_STATE].manual, SYSTEM_CONTROL);
		}
		else
		{
			if(Endpoint_Get_State_Change(&device.endpoint[i]))
				Device_Power_State_Control(device.endpoint[i].id, device.endpoint[i].state[POWER_STATE].manual, SYSTEM_CONTROL);
			else
				Device_Power_State_Control(device.endpoint[i].id, device.endpoint[i].state[POWER_STATE].current, SYSTEM_CONTROL);
		}
		vTaskDelay(100 / portTICK_PERIOD_MS);
	}
}

/** @fn void Device_State_Change_Monitor_Task(void *pvParameters)
 *  @brief This task control all the device controls.
 *  @param pvParameters Parameters to pass to the task.
 *  @remark Function does not return anything.
 */
void Device_State_Change_Monitor_Task(void *pvParameters)
{
	bool device_state_reported = false;
	int32_t nw_state_report_time = DEVICE_RSSI_REPORT_TIME;

#if DEVICE_MANUAL_REBOOT
	int16_t manual_reboot_time = DEVICE_MANUAL_REBOOT_TIME;   // in multiple of task delay i.e. 100 msec.
#endif /* DEVICE_MANUAL_REBOOT */

	HA_WDT_initialize(60);

#if DEVICE_RESTORATION
	Device_State_Restore();
#endif /* DEVICE_RESTORATION */

	while(true)
	{
		/*****************************************************
		 * DEVICE ON NETWORK CONNECT STATE
		 *****************************************************/
		if((device.networkState == DEVICE_ONLINE) && (!device_state_reported))
		{
			if(device.lastRebootState != SYSTEM_REBOOT)
			{
				if(device.lastRebootState > SYSTEM_REBOOT)
				{
					Action_Device_Reboot_Report(device.lastRebootState);
				}
				device.lastRebootState = SYSTEM_REBOOT;
				device_config_set(device);
			}
			// report network health
			nw_state_report_time = 10;
			device_state_reported = true;
		}
		else if(device.networkState == DEVICE_OFFLINE)
		{
			device_state_reported = false;
		}
		/*****************************************************
		 * RESET SWITCH STATE CHANGE
		 *****************************************************/
//      if (HA_gpio_get (device.resetSwitch))
//	{
//	  reset_switch_time--;
//	  if (reset_switch_time == 0)
//	    {
////				Device_Delete();
//	    }
//	}
//      else
//	{
//	  reset_switch_time = DEVICE_RESET_HOLD_TIME;
//	}
		/*****************************************************
		 * ENDPOINT_51 STATE CHANGE
		 *****************************************************/
		for(int i = 0; i < device.numEndpoints; i++)
		{
			if(Endpoint_Get_State_Change(&device.endpoint[i]))
			{
				Device_Power_State_Control(device.endpoint[i].id, device.endpoint[i].state[POWER_STATE].manual, MANUAL_CONTROL);
#if DEVICE_MANUAL_REBOOT
//	      if (manual_reboot_time)
				{
					manual_reboot_time = DEVICE_MANUAL_REBOOT_TIME;
					device.endpoint[i].stateChangeCount++;
					if(device.endpoint[i].stateChangeCount >= DEVICE_MANUAL_REBOOT_STATE_CHANGE_CONUT)
					{
						Device_Reboot(MANUAL_REBOOT);
					}
				}
#endif /* DEVICE_MANUAL_REBOOT */
			}
		}

#if DEVICE_MANUAL_REBOOT
		/*****************************************************
		 * MANUAL REBOOT STATE CHANGE
		 *****************************************************/
		if(manual_reboot_time)
		{
			manual_reboot_time--;
			if(manual_reboot_time <= 0)
			{
				for(int i = 0; i < device.numEndpoints; i++)
				{
					device.endpoint[i].stateChangeCount = 0;
				}
			}
		}
#endif /* DEVICE_MANUAL_REBOOT */

#if DEVICE_RESTORATION
		device.restoration.timeOut--;
		if(device.restoration.timeOut == 0)
		{
			if(!device.restoration.isdeviceStateStored)
			{
				if((!device.isRunnuingOTA) && (!device.isRunnuingCalibration))
				{
					device_config_set(device);
				}
				device.restoration.isdeviceStateStored = true;
			}
			device.restoration.timeOut = DEVICE_RESTORATION_TIMEOUT;
		}
#endif /* DEVICE_RESTORATION */

		/*****************************************************
		 * NETWORK PARAMS REPORT TIME
		 *****************************************************/
		nw_state_report_time--;
		if(nw_state_report_time <= 0)
		{
			int rssi = Network_Get_RSSI();
			if((rssi != 0) && (device.networkState == DEVICE_ONLINE) && (!device.isRunnuingOTA) && (!device.isRunnuingCalibration))
			{
				Action_Device_Health_Check_Report(device.wifi.ssid, rssi);
			}
			nw_state_report_time = DEVICE_RSSI_REPORT_TIME;
		}

		if(device.deleteSmartDevice)
		{
			Device_Delete();
		}

		HA_WDT_reset();
		vTaskDelay(100 / portTICK_PERIOD_MS);
	}
}

/**************************************************************************************************
 * @brief   Initialize the device.
 **************************************************************************************************/
int Device_Initialize(void)
{
	int ret = RET_OK;

	memset(&device, 0, sizeof(device_t));

	device = (device_t )DEFAULT_DEVICE_CONFIG();

	uint8_t level_switches[2] = { device.endpoint[0].slotNum, device.endpoint[1].slotNum };

	log_info(DEVICE, "*********** %s : %s ***************", device.manufacturerName, device.productName);

	ret = HA_indicator_new_init(device.indicator.redLed, device.indicator.greenLed, device.indicator.blueLed, device.indicator.isInverted,
	device.productName);
	if(ret != RET_OK)
		return ret;

	ret = HA_FATFS_initialize();
	if(ret != RET_OK)
		return ret;

	device_config_get(&device);

	if((strlen(device.wifi.ssid) <= 1) || (strlen(device.wifi.psw) <= 1))
	{
		HA_NVS_Read_String((char*) SSID_STR, device.wifi.ssid);
		HA_NVS_Read_String((char*) PSW_STR, device.wifi.psw);
	}

	ret = HA_get_mac_address(device.macAddress);
	if(ret != RET_OK)
		return ret;

	deviceSemaphore = xSemaphoreCreateRecursiveMutex();

	ret = Endpoint_Initialize(&device);
	if(ret != RET_OK)
		return ret;

	ret = HA_level_control_initialize(level_switches, 2, &deviceSemaphore);
	if(ret != RET_OK)
		return ret;

#if FAN_REGULATOR_CALIBRATION
	ret = fan_regulator_initialize();
	if(ret != RET_OK)
		return ret;
#endif

	BaseType_t xret;
	xret = xTaskCreate(Device_State_Change_Monitor_Task, "device_state", (1024 * 10), NULL, 10, &device_handle);
	if(xret != pdPASS)
	{
		return RET_FAIL;
	}

#if ENERGY_CALIBRATION
	Start_Energy_Monitoring();
#endif

	return ret;
}
