/** @file actions.c
 *  @brief Smart Device Action specific Information.
 */

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "phy_log.h"
#include "phy_rtc.h"
#include "phy_aws.h"
#include "phy_utils.h"
#include "phy_indicator.h"
#include "phy_regulator.h"
#include "phy_level_control.h"

#include "device.h"
#if FAN_REGULATOR_CALIBRATION
#include "regulator.h"
#endif
#include "actions.h"
#include "networks.h"
#include "status_code.h"
#include "json_composer.h"
#include "energy_monitor.h"

/** @brief Tag for Log */
char ACTIONS_TAG[] = "ACTIONS";

/**************************************************************************************************
 *  @brief Smart Device Delete Action
 **************************************************************************************************/
int Action_Device_Delete(delete_t *request)
{
	int ret = RET_OK;
	if((strcmp(request->manufacturer, device.manufacturerName) == RET_OK) && (strcmp(request->product, device.productName) == RET_OK)
	&& (strcmp(request->address.mac, device.macAddress) == RET_OK))
	{
		request->status = CREATED;
		ret = JSON_Compose_Response_Delete(request);
		if(ret == RET_OK)
		{
			device.deleteSmartDevice = true;
		}
	}
	else
	{
		request->status = BAD_REQUEST;
		ret = JSON_Compose_Response_Delete(request);
	}
	return ret;
}
/**************************************************************************************************
 *  @brief Smart Device Remove Request Action
 **************************************************************************************************/
int Action_Device_Remove(remove_t *remove)
{
	int ret = RET_OK;
	remove->status = OK_EVERYTHING_IS_NORMAL;
	for(int i = 0; i < device.numEndpoints; i++)
	{
		if(device.endpoint[i].id == remove->url.address.endpoint)
		{
			device.endpoint[i].numCapabilities = 0;
		}
	}
	ret = Device_Remove_Replace(remove->url.address.endpoint, false);
	if(ret == BAD_REQUEST)
		remove->status = BAD_REQUEST;
	else if(ret != RET_OK)
		remove->status = INTERNAL_SERVER_ERROR;

	ret = JSON_Compose_Response_Remove(remove);
	return ret;
}
/**************************************************************************************************
 *  @brief Smart Device Replace Request Action
 **************************************************************************************************/
int Action_Device_Replace(replace_t *replace)
{
	int ret = RET_OK;
	replace->status = INTERNAL_SERVER_ERROR;
	for(int i = 0; i < device.numEndpoints; i++)
	{
		if(device.endpoint[i].id == replace->url.address.endpoint)
		{
			device.endpoint[i].numCapabilities = 0;
			for(int j = 0; j < replace->numCapabilities; j++)
			{
				if((strcmp(replace->capability[j].capabilityName, "powerControl") == RET_OK)
				|| (strcmp(replace->capability[j].capabilityName, "levelControl") == RET_OK))
				{
					device.endpoint[i].numCapabilities++;
				}
			}

			if(strcmp(replace->supportedDeviceLoadType, "constant") == 0)
			{
				device.endpoint[i].loadType = CONSTANT_LOAD;
			}
			else
			{
				device.endpoint[i].loadType = VARIABLE_LOAD;
			}
			replace->status = OK_EVERYTHING_IS_NORMAL;
			Device_Remove_Replace(replace->url.address.endpoint, true);
		}
	}

	ret = JSON_Compose_Response_Replace(replace);
	return ret;
}

/**************************************************************************************************
 *  @brief Smart Device Power Control Action
 **************************************************************************************************/
int Action_Device_Control(request_t *request)
{
	int ret = RET_OK;

	if(strcmp(request->url.address.mac, device.macAddress) == RET_OK)
	{
		for(int i = 0; i < request->body.numActions; i++)
		{
			if(strcmp(request->body.action[i].name, "on") == RET_OK)
			{
				ret = Device_Power_State_Control(request->url.address.endpoint, POWER_ON, AWS_CONTROL);
				if(ret != RET_OK)
					return ret;
				request->body.numResponses++;
			}
			else if(strcmp(request->body.action[i].name, "off") == RET_OK)
			{
				Device_Power_State_Control(request->url.address.endpoint, POWER_OFF, AWS_CONTROL);
				request->body.numResponses++;
			}
			else if(strcmp(request->body.action[i].name, "moveToLevelWithOnOff") == RET_OK
			|| strcmp(request->body.action[i].name, "moveToLevel") == RET_OK)
			{
				if(request->body.action[0].payload[0].data[0].value < 12)
					request->body.action[0].payload[0].data[0].value = 0;

				Device_Level_Control(request->url.address.endpoint, request->body.action[0].payload[0].data[0].value,
				request->body.action[0].payload[0].data[1].value, AWS_CONTROL);
				request->body.numResponses++;
			}
		}

		if(request->body.numResponses == request->body.numActions)
		{
			request->status = OK_EVERYTHING_IS_NORMAL;
		}
		else
		{
			request->status = INTERNAL_SERVER_ERROR;
		}
		JSON_Compose_Response_Default(RESPONSE_MESSAGE, request);
	}
	return ret;
}

/**************************************************************************************************
 *  @brief Performs calibration for the fan regulator device
 **************************************************************************************************/
int Action_Fan_Regulator_Calibration(request_t *request)
{
	int rc = RET_OK;
#if FAN_REGULATOR_CALIBRATION
	Device_Fan_Regulator_Calibration(request);
#endif
	return rc;
}

/**************************************************************************************************
 *  @brief Energy Monitoring Calibration start/stop response Action.
 **************************************************************************************************/
int Action_Energy_Monitor_Calibration_Request(request_t *request)
{
	int ret = RET_OK;

	if(strcmp(request->body.action[0].name, "stopEnergyCalibration") == RET_OK)
	{
		Stop_Device_Calibration();
		request->status = OK_EVERYTHING_IS_NORMAL;
		JSON_Compose_Response_Default(RESPONSE_MESSAGE, request);
	}
	else if(strcmp(request->body.action[0].name, "startEnergyCalibration") == RET_OK)
	{
		calibration_request_t calibration = { 0 };
		strcpy(calibration.userId, request->headers.userId);
		strcpy(calibration.requestId, request->headers.requestId);

		Start_Device_Calibration(&calibration);
	}
	return ret;
}

/**************************************************************************************************
 *  @brief Energy Monitoring enable/disable response Action.
 **************************************************************************************************/
int Action_Energy_Monitor_Request(request_t *request)
{
	int ret = RET_OK;

	if(strcmp(request->body.action[0].name, "disableEnergyMonitoring") == RET_OK)
	{
		Stop_Energy_Monitoring(0);
		Energy_Monitor_Config(false);
		request->status = OK_EVERYTHING_IS_NORMAL;
		JSON_Compose_Response_Default(RESPONSE_MESSAGE, request);
	}
	else if(strcmp(request->body.action[0].name, "enableEnergyMonitoring") == RET_OK)
	{
		Energy_Monitor_Config(true);
		Start_Energy_Monitoring();
		request->status = OK_EVERYTHING_IS_NORMAL;
		JSON_Compose_Response_Default(RESPONSE_MESSAGE, request);
	}
	return ret;
}

/**************************************************************************************************
 *  @brief Smart Device get state Action.
 **************************************************************************************************/
int Action_Get_Device_Configuration_Request(request_t *request)
{
	int rc = RET_OK;

	if(strcmp(request->body.action[0].name, "getDeviceConfigurations") == RET_OK)
	{
		request->status = OK_EVERYTHING_IS_NORMAL;
	}
	else
	{
		request->status = INTERNAL_SERVER_ERROR;
	}
	JSON_Compose_Response_Device_Configuration(RESPONSE_MESSAGE, request);
	return rc;
}

/**************************************************************************************************
 *  @brief Energy monitoring calibration successful response Action.
 **************************************************************************************************/
int Action_Energy_Monitor_Calibration_Response(char *userId, char *requestId, bool isCalibrationCompleted)
{
	request_t request = { 0 };
	strcpy(request.headers.intent, "energyMonitorCalibrate");
	strcpy(request.headers.userId, userId);
	strcpy(request.headers.requestId, requestId);

	strcpy(request.url.protocol, "mqtt");
	strcpy(request.url.manufacturer, device.manufacturerURLName);
	strcpy(request.url.product, device.productURLName);
	strcpy(request.url.address.mac, device.macAddress);

	if(isCalibrationCompleted)
	{
		request.status = OK_EVERYTHING_IS_NORMAL;
	}
	else
	{
		request.status = INTERNAL_SERVER_ERROR;
	}

	return JSON_Compose_Response_Default(REPORT_MESSAGE, &request);
}

/**************************************************************************************************
 *  @brief Smart Device Endpoint State Change Report Action.
 **************************************************************************************************/
int Action_Device_State_Change_Report(uint8_t endpoint, ep_state_t state)
{
	report_t report = { 0 };

	report.endpiont = endpoint;
	report.state[0].data = state.current;
	strcpy(report.state[0].name, state.name);
	strcpy(report.intent, "report.stateChange");
	report.state[0].stateType = state.stateType;
	report.numStates = 1;

	return JSON_Compose_Report_State_Change(report);
}

/**************************************************************************************************
 *  @brief Smart Device WiFi Health Check Report Action.
 **************************************************************************************************/
int Action_Device_Health_Check_Report(char *ssid, int rssi)
{
	uint32_t time = phy_RTC_get_epoch_time();
	return JSON_Compose_Report_Health_Check(ssid, rssi, time);
}

/**************************************************************************************************
 *  @brief Smart Device Reboot/Restart Report Action.
 **************************************************************************************************/
int Action_Device_Reboot_Report(reboot_condition_t condition)
{
	char conditon_str[50] = { 0 };
	switch(condition)
	{
		case DELETE_UNCONFIGURED_REBOOT:
			strcpy(conditon_str, "");
		break;
		case SYSTEM_REBOOT:
			strcpy(conditon_str, "SYSTEM");
		break;
		case OTA_REBOOT:
			strcpy(conditon_str, "OTA");
		break;
		case MANUAL_REBOOT:
			strcpy(conditon_str, "MANUAL");
			JSON_Compose_Response_Device_Configuration(REPORT_MESSAGE, NULL);
		break;
	}

	if(condition != DELETE_UNCONFIGURED_REBOOT)
	{
		uint32_t time = phy_RTC_get_epoch_time();
		return JSON_Compose_Report_Reboot_State(conditon_str, time);
	}
	return RET_OK;
}

/**************************************************************************************************
 *  @brief Handles the response for the regulator calibration action.
 **************************************************************************************************/
int Action_Regulator_Calibration_Response(request_t *request)
{
	JSON_Compose_Response_Default(REPORT_MESSAGE, request);
	return RET_OK;
}
