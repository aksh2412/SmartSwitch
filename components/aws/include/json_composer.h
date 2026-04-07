/** @file json_composer.h
 *  @brief  Json Composing of Request, Response and Reports of Smart Device.
 *  @details json_composer.h is an header file that contains functions to compose JSON payloads for different IoT device operations.
 *  These functions take parameters and create JSON strings that can be sent as payloads to an IoT platform or a cloud server.
 *  The file includes functions for composing JSON payloads for device status, device control, and device registration,
 *  among others. The functions in json_composer.c are designed to work with the IoT platform used in the project and the
 *  JSON schema used by the platform.
 */
#ifndef JSON_COMPOSER_H
#define JSON_COMPOSER_H

#include "phy_aws.h"
#include "request_types.h"
#include "energy_monitor.h"

/** @enum incident_type_t
 *  @brief Energy Monitoring Incident Types. (ESP32)
 */
typedef enum
{
	SWELL_VOLTAGE = 0, /**< 0 - Energy Monitoring Swell Voltage */
	DIP_VOLTAGE, /**< 1 - Energy Monitoring Dip Voltage */
	OVER_CURRENT, /**< 2 - Energy Monitoring Over Current */
} incident_type_t;

/** 
 *  @fn int JSON_Compose_Response_Error(uint16_t status_code, char *key)
 *  @brief Composes a JSON response for an error with the specified status code and key.
 *  @details
 *  This function takes a uint16_t status_code and a char pointer key as input, composes a JSON response for an error
 *  with the specified status code and key, and returns the result as an integer. The resulting JSON response contains
 *  information about the error status code and any relevant data for the key.
 *
 *  @param status_code A uint16_t representing the error status code.
 *  @param key A char pointer representing the key for which the error occurred.
 *  @return An integer representing the result of composing the JSON response.
 */
int JSON_Compose_Response_Error(uint16_t status_code, char *key);

/** 
 *  @fn int JSON_Compose_Response_Delete(delete_t *delete_response)
 *  @brief Composes a JSON response for a delete operation with the specified delete response.
 *  @details
 *  This function takes a delete_t pointer delete_response as input, composes a JSON response for a delete operation with
 *  the specified delete response, and returns the result as an integer. The resulting JSON response contains information
 *  about the status of the delete operation and any relevant data for the delete response.
 *
 *  @param delete_response A delete_t pointer representing the delete response for which to compose the JSON response.
 *  @return An integer representing the result of composing the JSON response.
 */
int JSON_Compose_Response_Delete(delete_t *delete_response);

/** 
 *  @fn int JSON_Compose_Response_Replace(replace_t *replace)
 *  @brief Composes a JSON response for a replace operation with the specified replace response.
 *  @details
 *  This function takes a replace_t pointer replace as input, composes a JSON response for a replace operation with the
 *  specified replace response, and returns the result as an integer. The resulting JSON response contains information
 *  about the status of the replace operation and any relevant data for the replace response.
 *
 *  @param replace A replace_t pointer representing the replace response for which to compose the JSON response.
 *  @return An integer representing the result of composing the JSON response.
 */
int JSON_Compose_Response_Replace(replace_t *replace);

/** 
 *  @fn int JSON_Compose_Response_Remove(remove_t *remove)
 *  @brief Composes a JSON response for a remove operation with the specified remove response.
 *  @details
 *  This function takes a remove_t pointer remove as input, composes a JSON response for a remove operation with the
 *  specified remove response, and returns the result as an integer. The resulting JSON response contains information
 *  about the status of the remove operation and any relevant data for the remove response.
 *
 *  @param remove A remove_t pointer representing the remove response for which to compose the JSON response.
 *  @return An integer representing the result of composing the JSON response.
 */
int JSON_Compose_Response_Remove(remove_t *remove);

/** 
 *  @fn int JSON_Compose_Response_Default(message_type_t type, request_t *request)
 *  @brief Composes a default response message in JSON format.
 *  
 *  This function composes a JSON response message with default values based on the provided message type and request. 
 *  The message includes the type of message, the status code, and an empty payload.
 * 
 *  @param type The type of message for the response (e.g. GET, POST, PUT).
 *  @param request A pointer to the request message that the response is based on.
 *
 *  @return The length of the composed JSON message in bytes.
 */
int JSON_Compose_Response_Default(message_type_t type, request_t *request);

/** 
 *  @fn int JSON_Compose_Report_State_Change(report_t report)
 *  @brief Composes a JSON message for reporting a state change event
 *  @details This function takes a report_t structure containing information about the state change
 *  event that occurred. It composes a JSON message with this information and returns the message as a string.
 *  @param report A report_t structure containing information about the state change event.
 *  @return An integer representing the length of the composed JSON message.
 */
int JSON_Compose_Report_State_Change(report_t report);

/** 
 *  @fn int JSON_Compose_Report_Health_Check(char *ssid, int rssi, uint32_t time)
 *  @brief Composes a JSON message for reporting a health check event
 *  @details This function takes in the SSID of the network, the RSSI of the connection, and the time that
 *  the health check was performed. It composes a JSON message with this information and returns 
 *  the message as a string.
 *  @param ssid A string representing the SSID of the network.
 *  @param rssi An integer representing the RSSI of the connection.
 *  @param time An unsigned 32-bit integer representing the time that the health check was performed.
 *  @return An integer representing the length of the composed JSON message.
 */
int JSON_Compose_Report_Health_Check(char *ssid, int rssi, uint32_t time);

/** 
 *  @fn int JSON_Compose_Report_Reboot_State(char *reboot_condition, uint32_t reboot_time)
 *  @brief Composes a JSON message for reporting the state of a reboot event
 *  @details This function takes in a string describing the condition that triggered the reboot, and 
 *  the time that the reboot occurred. It composes a JSON message with this information and returns the
 *  message as a string.
 *  @param reboot_condition A string describing the condition that triggered the reboot.
 *  @param reboot_time An unsigned 32-bit integer representing the time that the reboot occurred.
 *  @return An integer representing the length of the composed JSON message.
 */
int JSON_Compose_Report_Reboot_State(char *reboot_condition, uint32_t reboot_time);

/** 
 *  @fn int JSON_Compose_Report_Energy_Monitor_State(endpoint_energy_t endpoint)
 *  @brief Composes a JSON report for the energy monitor state of the given endpoint.
 *  
 *  This function takes an endpoint_energy_t object as input, composes a JSON report for the energy monitor state
 *  of the given endpoint, and returns the result as an integer. The resulting JSON report contains information about
 *  the energy consumption, power usage, and other relevant data for the endpoint.
 *
 *  @param endpoint An endpoint_energy_t object representing the endpoint for which to compose the report.
 *  @return An integer representing the result of composing the JSON report.
 */
int JSON_Compose_Report_Energy_Monitor_State(endpoint_energy_t endpoint);

/** 
 *  @fn int JSON_Compose_Report_Energy_Monitor_Calibration_State(device_calibration_t calibration)
 *  @brief Composes a JSON message for reporting the calibration state of an energy monitor device
 *  @details This function takes in a device_calibration_t structure containing information about the 
 *  calibration state of the device. It composes a JSON message with this information and returns the message
 *  as a string.
 *  @param calibration A device_calibration_t structure containing information about the calibration state of the device.
 *  @return An integer representing the length of the composed JSON message.
 */
int JSON_Compose_Report_Energy_Monitor_Calibration_State(device_calibration_t calibration);

/**
 *  @fn int JSON_Compose_Report_Energy_Monitor_Recalibration_State(uint8_t endpointId)
 *  @brief Composes a JSON report for the recalibration state of the specified endpoint.
 *  
 *  This function takes a uint8_t endpointId as input, composes a JSON report for the recalibration state of the
 *  specified endpoint, and returns the result as an integer. The resulting JSON report contains information about
 *  the recalibration status and any relevant data for the endpoint.
 *
 *  @param endpointId An integer representing the endpoint for which to compose the report.
 *  @return An integer representing the result of composing the JSON report.
 */
int JSON_Compose_Report_Energy_Monitor_Recalibration_State(uint8_t endpointId);

/** 
 *  @fn int JSON_Compose_Report_Energy_Monitor_Incedent(incident_type_t incidentType, double value, uint32_t dateTime)
 *  @brief Composes a JSON report for an energy monitor incident.
 *  
 *  This function takes an incident_type_t object, a double value, and a uint32_t dateTime as input, composes a JSON
 *  report for the energy monitor incident with the specified type, value, and date/time, and returns the result as an
 *  integer. The resulting JSON report contains information about the incident type, value, and other relevant data.
 *
 *  @param incidentType An incident_type_t object representing the type of incident to report.
 *  @param value A double value representing the value of the incident.
 *  @param dateTime A uint32_t representing the date and time of the incident.
 *  @return An integer representing the result of composing the JSON report.
 */
int JSON_Compose_Report_Energy_Monitor_Incedent(incident_type_t incidentType, double value, uint32_t dateTime);

/**
 * @brief Compose a JSON response for device configuration.
 *
 * @details This function composes a JSON response for the device configuration based on the provided
 * message type and request.
 *
 * @param[in] type The type of the response message.
 * @param[in] request Pointer to the request structure.
 * @return Returns an integer value indicating the status of the operation.
 *         - 0: Success.
 *         - Negative value: An error occurred.
 */
int JSON_Compose_Response_Device_Configuration(message_type_t type, request_t *request);

/**
 * @fn int JSON_Compose_Report_Fan_Calibration_State(char *calibrationState, uint8_t total_slots, uint8_t percent[])
 * @brief Compose the JSON message for reporting the state of the fan calibration.
 *
 * @param calibrationState The state of the calibration as a string.
 * @param total_slots The total number of calibration slots.
 * @param percent The percentage of calibration for each slot.
 *
 * @return int Returns 0 on success, -1 on failure.
 */
int JSON_Compose_Report_Fan_Calibration_State(char *calibrationState, uint8_t total_slots, uint8_t percent[]);

#endif /* JSON_COMPOSER_H */

