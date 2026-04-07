/** @file json_composer.c
 *  @brief  Json Composing of Request, Response and Reports of Smart Device.
 *  @details json_composer.c is a source file that contains functions to compose JSON payloads for different IoT device operations.
 *  These functions take parameters and create JSON strings that can be sent as payloads to an IoT platform or a cloud server.
 *  The file includes functions for composing JSON payloads for device status, device control, and device registration,
 *  among others. The functions in json_composer.c are designed to work with the IoT platform used in the project and the
 *  JSON schema used by the platform.
 */

#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_system.h"

#include "device.h"
#include "phy_aws.h"
#include "phy_regulator.h"
#include "phy_log.h"
#include "phy_utils.h"
#include "networks.h"
#include "status_code.h"
#include "json_parser.h"
#include "esp_ota_ops.h"
#include "json_composer.h"
#include "energy_monitor.h"

/** @brief Tag for Log */
char COMPOSER[] = "JSON_COMPOSER";

/** @brief Maximum Length of Jason Header */
#define JSON_HEADER_STR_LEN			400
/** @brief Maximum Length of Jason URL */
#define JSON_URL_STR_LEN			200
/** @brief Maximum Length of Jason STATUS */
#define JSON_STATUS_STR_LEN			300
/** @brief Maximum Length of Jason BODY  */
#define JSON_BODY_STR_LEN			1124
/** @brief Maximum Length of Jason MESSAGE*/
#define JSON_MESSAGE_STR_LEN		2048

/** @brief Constant Variable Success*/
#define SUCCESS						0
/** @brief Constant Variable Failure*/
#define FAILURE						1

/** @struct response_t
 *  @brief A structure representing the response information.
 */
typedef struct
{
	char headers[JSON_HEADER_STR_LEN]; /**< A variable of type character array containing the header of the response. */
	char url[JSON_URL_STR_LEN]; /**< A variable of type character array containing the URL of the response. */
	char body[JSON_BODY_STR_LEN]; /**< A variable of type character array containing the body of the response. */
	char status[JSON_STATUS_STR_LEN]; /**< A variable of type character array containing the status of the response. */
} response_t;

/**
 *    @fn void JSON_Compose_Get_headers(headers_t *headers, char *string)
 *    @brief Composes a JSON formatted string with the given headers data.
 *    This function takes in a pointer to a headers_t struct which contains the header data,
 *    and a pointer to a character array that will hold the JSON formatted string. The function
 *    will then compose a JSON formatted string with the header data and store it in the
 *    provided character array.
 *    @param headers Pointer to a headers_t struct containing the header data to be composed.
 *    @param string Pointer to a character array to hold the resulting JSON formatted string.
 * 
 *    @remark Function does not return anything.
 *    @note The provided character array must be large enough to hold the resulting JSON string.
 */
void JSON_Compose_Get_headers(headers_t *headers, char *string)
{
	if(headers == NULL)
	{
		snprintf(string, JSON_HEADER_STR_LEN, "\"headers\":{\"source\":\"mqtt\"}");
	}
	else
	{
		snprintf(string, JSON_HEADER_STR_LEN, "\"headers\":{\"responseId\":\"%s\",\"intent\":\"%s\",\"userId\":\"%s\",\"source\":\"mqtt\"}",
		headers->requestId, headers->intent, headers->userId);
	}
}
/** @fn void JSON_Compose_Get_url(url_t *url, char *string)
 *    @brief Composes a JSON-formatted URL string from the given URL structure.
 *    This function takes a pointer to a URL structure and a character string, and composes a JSON-formatted
 *    URL string by serializing the URL components into a JSON object. The resulting string is written to
 *    the provided character string buffer.
 *    @param url Pointer to a URL structure containing the URL components.
 *    @param string Pointer to a character string buffer to store the resulting JSON-formatted URL string.
 *    @remark Function does not return anything.
 */
void JSON_Compose_Get_url(url_t *url, char *string)
{
	if(url == NULL)
	{
		snprintf(string, JSON_URL_STR_LEN, "\"url\":\"\"");
	}
	else if(url->address.endpoint == 0)
	{
		snprintf(string, JSON_URL_STR_LEN, "\"url\":\"%s://%s/%s/%s\"", url->protocol, url->manufacturer, url->product, url->address.mac);
	}
	else
	{
		snprintf(string, JSON_URL_STR_LEN, "\"url\":\"%s://%s/%s/%s/%d\"", url->protocol, url->manufacturer, url->product, url->address.mac,
		url->address.endpoint);
	}
}
/** @fn void JSON_Compose_Get_Status(uint16_t status_code, char *key, char *string)
 *    @brief Composes the status code JSON message.
 *    This function takes a status code and a key string, and composes a JSON message for the status code.
 *    @param status_code The status code to compose the message for.
 *    @param key The key string to use for the JSON message.
 *    @param string The buffer to store the composed JSON message.
 *    @remark Function does not return anything.
 */
void JSON_Compose_Get_Status(uint16_t status_code, char *key, char *string)
{
	char message[MSG_STR_LEN];
	memset(message, 0, sizeof(message));
	status_code_get_response_message(status_code, key, message);

	snprintf(string, JSON_STATUS_STR_LEN, "\"status\":{\"code\":%d,\"message\":\"%s\"}", status_code, message);
}

/**************************************************************************************************
 *  @brief Composes a JSON response for an error with the specified status code and key.
 **************************************************************************************************/
int JSON_Compose_Response_Error(uint16_t status_code, char *key)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	JSON_Compose_Get_headers(NULL, response.headers);

	JSON_Compose_Get_url(NULL, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{}");

	JSON_Compose_Get_Status(status_code, key, response.status);

	snprintf(message, sizeof(message), "{%s,%s,%s,%s}", response.headers, response.url, response.body, response.status);

	return AWS_IoT_Publish_message(RESPONSE_MESSAGE, message, strlen(message));
}
/** @fn int JSON_Compose_Report_Delete(delete_t *delete_response)
 * @brief Composes a JSON-formatted report of a delete operation.
 *
 * This function takes a pointer to a `delete_t` struct and composes a
 * JSON-formatted report of the delete operation described by that struct.
 *
 * @param delete_response Pointer to a `delete_t` struct describing the
 *                         delete operation to report on.
 *
 * @return Returns an integer representing the status of the operation. A
 *         return value of 0 indicates success, and a non-zero return value
 *         indicates an error occurred.
 */
int JSON_Compose_Report_Delete(delete_t *delete_response)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.delete");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, delete_response->address.mac);
	url.address.endpoint = 51;
	JSON_Compose_Get_url(&url, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{\"urls\" : [{%s}]}", response.url);

	snprintf(message, sizeof(message), "{%s, \"url\": \"\", %s}", response.headers, response.body);

	return AWS_IoT_Publish_message(RESPONSE_MESSAGE, message, strlen(message));
}
/**************************************************************************************************
 *  @brief Composes a JSON response for a delete operation with the specified delete response.
 **************************************************************************************************/
int JSON_Compose_Response_Delete(delete_t *delete_response)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	JSON_Compose_Get_headers(&delete_response->headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, delete_response->manufacturer);
	strcpy(url.product, delete_response->product);
	strcpy(url.address.mac, delete_response->address.mac);
	JSON_Compose_Get_url(&url, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{}");

	JSON_Compose_Get_Status(delete_response->status, delete_response->headers.intent, response.status);

	snprintf(message, sizeof(message), "{%s,%s,%s}", response.headers, response.body, response.status);

	int ret = AWS_IoT_Publish_message(RESPONSE_MESSAGE, message, strlen(message));
	if(ret == SUCCESS)
	{
		//for further use
	}
	return ret;
}

/**************************************************************************************************
 *  @brief Composes a JSON response for a remove operation with the specified remove response.
 **************************************************************************************************/
int JSON_Compose_Response_Remove(remove_t *remove)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	JSON_Compose_Get_headers(&remove->headers, response.headers);

	JSON_Compose_Get_url(&remove->url, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{ }");

	JSON_Compose_Get_Status(remove->status, remove->headers.intent, response.status);

	snprintf(message, sizeof(message), "{%s,%s,%s,%s}", response.headers, response.url, response.body, response.status);

	return AWS_IoT_Publish_message(RESPONSE_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON response for a replace operation with the specified replace response.
 **************************************************************************************************/
int JSON_Compose_Response_Replace(replace_t *replace)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	JSON_Compose_Get_headers(&replace->headers, response.headers);

	JSON_Compose_Get_url(&replace->url, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{ }");

	JSON_Compose_Get_Status(replace->status, replace->headers.intent, response.status);

	snprintf(message, sizeof(message), "{%s,%s,%s,%s}", response.headers, response.url, response.body, response.status);

	return AWS_IoT_Publish_message(RESPONSE_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a default response message in JSON format.
 **************************************************************************************************/
int JSON_Compose_Response_Default(message_type_t type, request_t *request)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	JSON_Compose_Get_headers(&request->headers, response.headers);

	JSON_Compose_Get_url(&request->url, response.url);

	snprintf(response.body, sizeof(response.body), "\"body\":{}");

	JSON_Compose_Get_Status(request->status, request->headers.intent, response.status);

	snprintf(message, sizeof(message), "{%s,%s,%s,%s}", response.headers, response.url, response.body, response.status);

	return AWS_IoT_Publish_message(type, message, strlen(message));
}

/**
 * @brief Compose a JSON response for device configuration.
 */
int JSON_Compose_Response_Device_Configuration(message_type_t type, request_t *request)
{
	response_t response;
	phy_regulator_state regulator_state = phy_regulator_get_state();
	device_calibration_t energy_calibration = Get_Energy_Monitoring_Calibration_Configuration();
	char message[JSON_MESSAGE_STR_LEN];

	if(type == RESPONSE_MESSAGE)
	{
		JSON_Compose_Get_headers(&request->headers, response.headers);

		JSON_Compose_Get_url(&request->url, response.url);
	}
	else
	{
		headers_t headers;
		strcpy(headers.intent, "report.smartDeviceConfigure");
		phy_get_UUID(headers.requestId, 32);
		strcpy(headers.userId, "unknown");
		JSON_Compose_Get_headers(&headers, response.headers);

		url_t url;
		strcpy(url.protocol, "mqtt");
		strcpy(url.manufacturer, device.manufacturerURLName);
		strcpy(url.product, device.productURLName);
		strcpy(url.address.mac, device.macAddress);
		url.address.endpoint = 0;
		JSON_Compose_Get_url(&url, response.url);
	}


	//Note: IDF version is not added due to its value is xxx-dirty version. will fix it letter & add it
	if(type == REPORT_MESSAGE || request->status == OK_EVERYTHING_IS_NORMAL)
	{
		const esp_app_desc_t *app_info = esp_ota_get_app_description();

		char firmware_str[200] = { 0 };
		snprintf(firmware_str, sizeof(firmware_str), "{\"firmware\":{\"projectName\":\"%s\",\"firmwareVersion\":%02.2f,\"buildDate\":\"%s\"}",
		(char*) app_info->project_name, (float) atof(app_info->version), (char*) app_info->date);

		char general_str[250] = { 0 };
		snprintf(general_str, sizeof(general_str), "\"ssid\":\"%s\",\"rssi\":%d,\"certificateId\":\"%s\", \"isEnergyMonitorCalibrated\": \"%s\", \"isFanRegulatorCalibrated\": \"%s\"", device.wifi.ssid, Network_Get_RSSI(),
		(char*) cert.id, (energy_calibration.isDeviceEnergyCalibrated == 0)?"false":"true", (regulator_state.is_calibrated == 0)?"false":"true");

		char energy_moniter_str[300] = { 0 };
		strcpy(energy_moniter_str,"\"energyMonitorCalibrate\":[");
		if (energy_calibration.isDeviceEnergyCalibrated)
		{
			char string[30] = "";
			for(int i = 0; i < MAX_ENDPOINTS; i++)
			{
				if((energy_calibration.endpoint[i].isEndpointEnergyCalibrated) && (energy_calibration.endpoint[i].activePower > MIN_ACTIVE_POWER))
				{
					if((i > 0) && (i < MAX_ENDPOINTS))
					{
						strcat(energy_moniter_str, ",");
					}

					snprintf(string, sizeof(string), "{\"endpoint\" : %d,", energy_calibration.endpoint[i].id);
					strcat(energy_moniter_str, string);
					snprintf(string, sizeof(string), "\"activePower\" : %f }", energy_calibration.endpoint[i].activePower);
					strcat(energy_moniter_str, string);
				}
			}
		}
			strcat(energy_moniter_str, "]");

		char regulator_str[300] = { 0 };
		strcpy(regulator_str,"\"fanRegulatorCalibrate\":[");
		if(regulator_state.is_calibrated)
		{
			char string[50] = "";
			for(int i = (regulator_state.total_slots - 1); i >= 0; i--)
			{
				sprintf(string,"{\"fanRegulatorStep\":%d",(i+1));
				strcat(regulator_str, string);
				sprintf(string,",\"calibratedValueForFanRegulator\":%d}",regulator_state.regulator_percentage[i]);
				strcat(regulator_str, string);
				if(i != 0)
				strcat(regulator_str, ",");
			}
		}
		strcat(regulator_str, "]}");

		if(type == RESPONSE_MESSAGE)
		snprintf(response.body, sizeof(response.body), "\"body\":{\"payloads\":[%s,%s,%s,%s]}", firmware_str, general_str,energy_moniter_str, regulator_str);
		else
		snprintf(response.body, sizeof(response.body), "\"body\":{\"state\": {\"payloads\":[%s,%s,%s,%s]}}", firmware_str, general_str,energy_moniter_str, regulator_str);
	}
	else
	{
		snprintf(response.body, sizeof(response.body), "\"body\":{}");
	}

	if(type == RESPONSE_MESSAGE)
	{
		JSON_Compose_Get_Status(request->status, request->headers.intent, response.status);
		snprintf(message, sizeof(message), "{%s,%s,%s,%s}", response.headers, response.url, response.body, response.status);
	}
	else
		snprintf(message, sizeof(message), "{%s,%s,%s}", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(type, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON message for reporting a state change event
 **************************************************************************************************/
int JSON_Compose_Report_State_Change(report_t report)
{
	response_t response;
	char state[500];
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, report.intent);
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = report.endpiont;

	JSON_Compose_Get_url(&url, response.url);

	if(strcmp(report.intent, "report.stateChange") == SUCCESS)
	{
		strcpy(state, "\"state\":{");
		for(int i = 0; i < report.numStates; i++)
		{
			char string[50];
			memset(string, 0, sizeof(string));

			if(i > 0)
				strcat(state, ",");

			switch(report.state[i].stateType)
			{
				case TYPE_POWER:
					snprintf(string, sizeof(string), "\"%s\":\"%s\"", "powerState", ((uint8_t) report.state[i].data) ? "on" : "off");
				break;
				case TYPE_LEVEL:
					snprintf(string, sizeof(string), "\"%s\":\"%s\"", "level", ((uint8_t) report.state[i].data) ? "on" : "off");
				break;
				case TYPE_UINT8:
				case TYPE_UINT16:
					snprintf(string, sizeof(string), "\"%s\":%d", report.state[i].name, (uint8_t) report.state[i].data);
				break;
				case TYPE_DOUBLE:
					snprintf(string, sizeof(string), "\"%s\":%f", report.state[i].name, report.state[i].data);
				break;
				case TYPE_BOOL:
					snprintf(string, sizeof(string), "\"%s\":%s", report.state[i].name, (report.state[i].data) ? "true" : "false");
				break;
			}
			strcat(state, string);
		}
		strcat(state, "}");
	}

	snprintf(response.body, sizeof(response.body), "\"body\":{%s}", state);

	snprintf(message, sizeof(message), "{%s,%s,%s}", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON message for reporting a health check event
 **************************************************************************************************/
int JSON_Compose_Report_Health_Check(char *ssid, int rssi, uint32_t time)
{
	response_t response;
	char state[500];
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.healthCheck");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = 0;
	JSON_Compose_Get_url(&url, response.url);

	char string[50];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"ssid\" : \"%s\", ", ssid);
	strcat(state, string);
	snprintf(string, sizeof(string), "\"rssi\" : %d,", rssi);
	strcat(state, string);
	snprintf(string, sizeof(string), "\"lastKnownTime\" : %ld", (long) time);
	strcat(state, string);
	strcat(state, "}");

	snprintf(response.body, sizeof(response.body), "\"body\":{ %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s , %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}
/**************************************************************************************************
 *  @brief Composes a JSON message for reporting the state of a reboot event
 **************************************************************************************************/
int JSON_Compose_Report_Reboot_State(char *reboot_condition, uint32_t reboot_time)
{
	response_t response;
	char state[500];
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.rebootControl");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = 0;
	JSON_Compose_Get_url(&url, response.url);

	char string[50];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"lastRebootState\" : \"%s\", ", reboot_condition);
	strcat(state, string);
	snprintf(string, sizeof(string), "\"lastRebootTime\" : %ld", (long) reboot_time);
	strcat(state, string);
	strcat(state, "}");

	snprintf(response.body, sizeof(response.body), "\"body\":{ %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s , %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Compose the JSON message for reporting the state of the fan calibration.
 **************************************************************************************************/
int JSON_Compose_Report_Fan_Calibration_State(char *calibrationState, uint8_t total_slots, uint8_t percent[])
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];
	char calibration_json[100] = "";
	int slots;
	slots = total_slots;

	headers_t headers;
	strcpy(headers.intent, "report.fanRegulatorCalibrate");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = 61;
	JSON_Compose_Get_url(&url, response.url);

	if(!strcmp(calibrationState, "failedCalibration"))
		strcpy(response.body, "\"body\":{\"state\":{\"isFanRegulatorCalibrated\":false,\"payloads\":[]}}");

	if(!strcmp(calibrationState, "finishCalibration"))
	{
		strcpy(response.body, "\"body\":{\"state\":{\"isFanRegulatorCalibrated\":true,\"payloads\":[");
		for(int i = 0; i < total_slots; i++)
		{
			if(slots == 1)
				snprintf(calibration_json, sizeof(calibration_json), "{\"fanRegulatorStep\":%d,\"calibratedValueForFanRegulator\":%d}", slots,
				percent[slots - 1]);
			else
				snprintf(calibration_json, sizeof(calibration_json), "{\"fanRegulatorStep\":%d,\"calibratedValueForFanRegulator\":%d},", slots,
				percent[slots - 1]);
			strcat(response.body, calibration_json);
			slots--;
		}

		strcat(response.body, "]}}");
	}

	snprintf(message, sizeof(message), "{%s,%s,%s}", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 * @brief Composes a JSON report containing the energy monitor state of an endpoint.
 **************************************************************************************************/
int JSON_Compose_Report_Energy_Monitor_State(endpoint_energy_t endpoint)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.energyMonitor");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = endpoint.id;
	JSON_Compose_Get_url(&url, response.url);

	char state[800] = { 0 };
	char string[50];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"energyMonitorTime\" : %u,", endpoint.dateTime);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"energyMonitorStatus\" : {");
	strcat(state, string);

	snprintf(string, sizeof(string), "\"powerSupply\" : \"%s\",", "AC");
	strcat(state, string);

	snprintf(string, sizeof(string), "\"rmsVoltage\" : %f,", endpoint.rmsVoltage);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"rmsCurrent\" : %f,", endpoint.rmsCurrent);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"activePower\" : %f,", endpoint.activePower);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"activeEnergy\" : %lf,", endpoint.activeEnergy);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"powerFactor\" : %f,", endpoint.powerFactor);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"frequency\" : %f,", endpoint.frequency);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"voltageCurrentAngle\" : %f,", endpoint.voltageToCurrentAngle);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"temperature\" : %f,", endpoint.temperature);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"reactivePower\" : %f,", endpoint.reactivePower);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"apparentPower\" : %f,", endpoint.apparentPower);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"reactiveEnergy\" : %lf,", endpoint.reactiveEnergy);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"apparentEnergy\" : %lf,", endpoint.apparentEnergy);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"isLoadConnected\" : %s", (endpoint.isLoadPresent) ? "true" : "false");
	strcat(state, string);

	strcat(state, "} }");

	snprintf(response.body, sizeof(response.body), "\"body\": { %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s, %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(ENERGY_MONITOR_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON message for reporting the calibration state of an energy monitor device
 **************************************************************************************************/
int JSON_Compose_Report_Energy_Monitor_Calibration_State(device_calibration_t calibration)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.energyMonitorCalibrate");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = 0;
	JSON_Compose_Get_url(&url, response.url);

	char state[1020] = { 0 };
	char string[200];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"isEnergyMonitorCalibrated\" : %s, ", (calibration.isDeviceEnergyCalibrated) ? "true" : "false");
	strcat(state, string);
	snprintf(string, sizeof(string), "\"payloads\" : [");
	strcat(state, string);

	int count = 0;

	for(int i = 0; i < MAX_ENDPOINTS; i++)
	{
		if((!calibration.endpoint[i].isConfigured) && (calibration.endpoint[i].activePower > MIN_ACTIVE_POWER))
		{
			if((i > 0) && (count > 0))
			{
				strcat(state, ",");
			}

			snprintf(string, sizeof(string), "{ \"endpoint\" : %d,", calibration.endpoint[i].id);
			strcat(state, string);
			snprintf(string, sizeof(string),
			"\"calibrationErrorMessage\" : \"We detected a device connected to the un-configured slot {slotNumber}.\" }");
			strcat(state, string);
			count++;
		}
		else if((calibration.endpoint[i].isConfigured) && (!calibration.endpoint[i].isEndpointEnergyCalibrated)
		&& (calibration.endpoint[i].activePower < MIN_ACTIVE_POWER))
		{
			if((i > 0) && (count > 0))
			{
				strcat(state, ",");
			}

			snprintf(string, sizeof(string), "{ \"endpoint\" : %d,", calibration.endpoint[i].id);
			strcat(state, string);
			snprintf(string, sizeof(string),
			"\"calibrationErrorMessage\" : \"The device connected to slot {slotNumber} could be less than 0.2 watt or no device was connected to this slot.\" }");
			strcat(state, string);
			count++;
		}
		else if((calibration.endpoint[i].isEndpointEnergyCalibrated) && (calibration.endpoint[i].activePower > MIN_ACTIVE_POWER))
		{
			if((i > 0) && (count > 0))
			{
				strcat(state, ",");
			}

			snprintf(string, sizeof(string), "{\"endpoint\" : %d,", calibration.endpoint[i].id);
			strcat(state, string);
			snprintf(string, sizeof(string), "\"activePower\" : %f }", calibration.endpoint[i].activePower);
			strcat(state, string);
			count++;
		}
	}

	strcat(state, "] }");

	snprintf(response.body, sizeof(response.body), "\"body\": { %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s, %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON report for the energy monitoring recalibration state of the specified endpoint.
 **************************************************************************************************/
int JSON_Compose_Report_Energy_Monitor_Recalibration_State(uint8_t endpointId)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;
	strcpy(headers.intent, "report.energyMonitorCalibrate");
	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = endpointId;
	JSON_Compose_Get_url(&url, response.url);

	char state[800] = { 0 };
	char string[200];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"isEnergyMonitorCalibrated\" : %s,", "false");
	strcat(state, string);
	snprintf(string, sizeof(string), "\"payloads\" : [");
	strcat(state, string);

	snprintf(string, sizeof(string), "{\"endpoint\" : %d,", endpointId);
	strcat(state, string);

	if(endpointId != 0)
	{
		snprintf(string, sizeof(string),
		"\"calibrationErrorMessage\" : \"The slot {slotNumber} is not calibrated for the energy monitoring, please try to re-calibrate {productDisplayName} device.\" }");
		strcat(state, string);
	}
	else
	{
		snprintf(string, sizeof(string),
		"\"calibrationErrorMessage\" : \"One of the appliances connected to the configured slots has changed their behavior, please try to re-calibrate {productDisplayName} device.\" }");
		strcat(state, string);
	}

	strcat(state, "] }");

	snprintf(response.body, sizeof(response.body), "\"body\": { %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s, %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(REPORT_MESSAGE, message, strlen(message));
}

/**************************************************************************************************
 *  @brief Composes a JSON report for an energy monitor incident.
 **************************************************************************************************/
int JSON_Compose_Report_Energy_Monitor_Incedent(incident_type_t incidentType, double value, uint32_t dateTime)
{
	response_t response;
	char message[JSON_MESSAGE_STR_LEN];

	headers_t headers;

	url_t url;
	strcpy(url.protocol, "mqtt");
	strcpy(url.manufacturer, device.manufacturerURLName);
	strcpy(url.product, device.productURLName);
	strcpy(url.address.mac, device.macAddress);
	url.address.endpoint = 0;
	JSON_Compose_Get_url(&url, response.url);

	char state[800] = { 0 };
	char string[50];
	strcpy(state, "\"state\":{");
	snprintf(string, sizeof(string), "\"energyMonitorTime\" : %u,", dateTime);
	strcat(state, string);

	snprintf(string, sizeof(string), "\"energyMonitorStatus\" : {");
	strcat(state, string);

	if(incidentType == OVER_CURRENT)
	{
		strcpy(headers.intent, "incident.overCurrent");
		snprintf(string, sizeof(string), "\"overCurrent\" : %f", value);
		strcat(state, string);
	}
	else if(incidentType == DIP_VOLTAGE)
	{
		strcpy(headers.intent, "incident.dipVoltage");
		snprintf(string, sizeof(string), "\"dipVoltage\" : %f", value);
		strcat(state, string);
	}
	else if(incidentType == SWELL_VOLTAGE)
	{
		strcpy(headers.intent, "incident.swellVoltage");
		snprintf(string, sizeof(string), "\"swellVoltage\" : %f", value);
		strcat(state, string);
	}
	strcat(state, "} }");

	phy_get_UUID(headers.requestId, 32);
	strcpy(headers.userId, "unknown");
	JSON_Compose_Get_headers(&headers, response.headers);

	snprintf(response.body, sizeof(response.body), "\"body\": { %s }", state);

	snprintf(message, sizeof(message), "{ %s, %s, %s }", response.headers, response.url, response.body);

	return AWS_IoT_Publish_message(ENERGY_MONITOR_MESSAGE, message, strlen(message));
}
