/** @file json_parser.c
 *  @brief  Contains function for Composing Json String for Smart Device responses and reports.
 */

#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "jsmn.h"
#include "phy_aws_utils.h"

#include "phy_log.h"

#include "device.h"
#include "actions.h"
#include "status_code.h"
#include "json_parser.h"
#include "json_composer.h"

/** @brief Tag for Log */
char PARSER_TAG[] = "JSON_PARSER";

/** @fn jsmntok_t *findArrayToken(int index, jsmntok_t *token)
 *
 *    @brief Finds the jsmntok_t token for the array at the specified index in the JSON data.
 *    This function takes an index value and a pointer to a jsmntok_t token that represents a JSON data structure.
 *    It returns the jsmntok_t token for the array at the specified index, or NULL if the index is out of range or the token is not an array.
 *    @param index The zero-based index of the desired array token.
 *    @param token Pointer to the jsmntok_t token that represents the JSON data.
 *    @return A pointer to the jsmntok_t token for the array at the specified index, or NULL if the index is out of range or the token is not an array.
 */
jsmntok_t* findArrayToken(int index, jsmntok_t *token)
{
	int j = 0;
	jsmntok_t *result = NULL;
	for(int i = 0; i <= index; i++)
	{
		result = (token + 1 + j);
		while(result->end > (token + 1 + ( ++j))->end);
	}
	return result;
}
/** @fn int JSON_Parse_Request_Header(char *message, jsmntok_t *tokens, headers_t *headers)
 *  @brief Parse the request headers from a JSON message
 *  @param message The JSON message containing the request headers
 *  @param tokens An array of jsmntok_t tokens representing the JSON message
 *  @param headers The structure to store the parsed headers
 * 
 *  @return 0 on success, -1 on failure
 */
int JSON_Parse_Request_Header(char *message, jsmntok_t *tokens, headers_t *headers)
{
	int rc = ESP_OK;
	jsmntok_t *headertok, *extracttok;
	memset(headers, 0, sizeof(headers_t));

	headertok = phy_aws_find_json_token("headers", message, tokens);
	if(headertok)
	{
		extracttok = phy_aws_find_json_token("requestId", message, headertok);
		if(extracttok)
		{
			rc = phy_aws_parse_string_value(headers->requestId, sizeof(headers->requestId), message, extracttok);
			if(ESP_OK != rc)
			{
				log_error(PARSER_TAG, "%s : unable to parse requestId : %d", __func__, rc);
				return rc;
			}
			log_info(PARSER_TAG, "%s : requestId : %s", __func__, headers->requestId);
		}
		extracttok = phy_aws_find_json_token("userId", message, headertok);
		if(extracttok)
		{
			rc = phy_aws_parse_string_value(headers->userId, sizeof(headers->userId), message, extracttok);
			if(ESP_OK != rc)
			{
				log_error(PARSER_TAG, "%s : unable to parse userId : %d", __func__, rc);
				return rc;
			}
			log_info(PARSER_TAG, "%s : userId : %s", __func__, headers->userId);
		}
		extracttok = phy_aws_find_json_token("intent", message, headertok);
		if(extracttok)
		{
			rc = phy_aws_parse_string_value(headers->intent, sizeof(headers->intent), message, extracttok);
			if(ESP_OK != rc)
			{
				log_error(PARSER_TAG, "%s : unable to parse intent : %d", __func__, rc);
				return rc;
			}
			log_info(PARSER_TAG, "%s : intent : %s", __func__, headers->intent);
		}

		if(strcmp(headers->intent, "discovery") == ESP_OK)
		{
			extracttok = phy_aws_find_json_token("timeOut", message, headertok);
			if(extracttok)
			{
				rc = phy_aws_pare_integer_16_bits((int16_t*) &headers->timeOut, message, extracttok);
				if(ESP_OK != rc)
				{
					log_error(PARSER_TAG, "%s : unable to parse timeOut : %d", __func__, rc);
					return rc;
				}
				log_info(PARSER_TAG, "%s : timeOut : %d", __func__, (uint8_t ) headers->timeOut);
			}
		}
		return rc;
	}
	return rc;
}
/**
 * @fn int JSON_Parse_Request_URL(char *message, jsmntok_t *tokens, url_t *url)
 * @brief Parses the URL from the given JSON request message and stores it in the given URL struct.
 * 
 * @param message The JSON request message.
 * @param tokens An array of JSON tokens.
 * @param url A pointer to the URL struct where the parsed URL will be stored.
 * @return An integer indicating the success or failure of the function.
 *         Returns 0 on success and a -1 on failure.
 */
int JSON_Parse_Request_URL(char *message, jsmntok_t *tokens, url_t *url)
{
	int rc = ESP_OK;
	jsmntok_t *urltok;
	char url_string[URL_STR_LEN];
	memset(url, 0, sizeof(url_t));

	urltok = phy_aws_find_json_token("url", message, tokens);
	if(urltok)
	{
		rc = phy_aws_parse_string_value(url_string, sizeof(url_string), message, urltok);
		if(ESP_OK != rc)
		{
			log_error(PARSER_TAG, "%s : unable to parse url : %d", __func__, rc);
			return rc;
		}

		int NOE = 0;
		char *String;
		String = malloc(128);

		String = strtok(url_string, "/");
		while(String != NULL)
		{
			if(NOE == 0)
			{
				if(strstr(String, "mqtt") != NULL)
					strcpy(url->protocol, "mqtt");
				else
					rc = 2;
			}
			else if(NOE == 1)
			{
				strcpy(url->manufacturer, String);
				if(url->manufacturer == NULL)
					rc = 3;
			}
			else if(NOE == 2)
			{
				strcpy(url->product, String);
				if(url->product == NULL || ((strcmp(url->product, device.productURLName) != ESP_OK)))
					rc = 4;
			}
			else if(NOE == 3)
			{
				strcpy(url->address.mac, String);
				if(url->address.mac == NULL || (strcmp(url->address.mac, device.macAddress) != ESP_OK))
					rc = 5;
			}
			else if(NOE == 4)
			{
				url->address.endpoint = atoi(String);
			}
			String = strtok(NULL, "/");
			NOE++;
		}
		free(String);
		log_info(PARSER_TAG, "%s : protocol : %s", __func__, url->protocol);
		log_info(PARSER_TAG, "%s : manufacturer : %s", __func__, url->manufacturer);
		log_info(PARSER_TAG, "%s : product : %s", __func__, url->product);
		log_info(PARSER_TAG, "%s : macAddress : %s", __func__, url->address.mac);
		log_info(PARSER_TAG, "%s : endpoint : %d", __func__, url->address.endpoint);
		return rc;
	}
	return ESP_FAIL;
}
/**
 * @fn int JSON_Parse_Request_Delete(char *message, jsmntok_t *tokens, delete_t *delete)
 * @brief Parses a JSON request message to extract delete information.
 *
 * @param message The JSON message to parse.
 * @param tokens An array of tokens to store the parsed data.
 * @param delete A pointer to a delete_t struct to store the parsed delete information.
 *
 * @return Returns 0 on success, or an error code on failure.
 *
 * @note The message and tokens pointers must not be NULL, and the delete pointer must point
 *       to a valid delete_t struct.
 */
int JSON_Parse_Request_Delete(char *message, jsmntok_t *tokens, delete_t *delete)
{
	int rc = 0;
	jsmntok_t *bodytok, *payloads, *payload, *payload_ex, *smart_device, *mac_addr;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		payloads = phy_aws_find_json_token("payloads", message, bodytok);
		if(payloads)
		{
			for(int i = 0; i < payloads->size; i++)
			{
				payload = findArrayToken(i, payloads);
				payload_ex = phy_aws_find_json_token("manufacturerName", message, payload);
				if(payload_ex)
				{
					rc = phy_aws_parse_string_value(delete->manufacturer, sizeof(delete->manufacturer), message, payload_ex);
					if(ESP_OK != rc)
					{
						log_error(PARSER_TAG, "%s : unable to parse manufacturerName : %d", __func__, rc);
						return rc;
					}
					log_info(PARSER_TAG, "%s : manufacturer : %s", __func__, delete->manufacturer);
				}

				payload_ex = phy_aws_find_json_token("productName", message, payload);
				if(payload_ex)
				{
					rc = phy_aws_parse_string_value(delete->product, sizeof(delete->product), message, payload_ex);
					if(ESP_OK != rc)
					{
						log_error(PARSER_TAG, "%s : unable to parse productName : %d", __func__, rc);
						return rc;
					}
					log_info(PARSER_TAG, "%s : product : %s", __func__, delete->product);
				}

				payload_ex = phy_aws_find_json_token("modelNumber", message, payload);
				if(payload_ex)
				{
					rc = phy_aws_parse_string_value(delete->model, sizeof(delete->model), message, payload_ex);
					if(ESP_OK != rc)
					{
						log_error(PARSER_TAG, "%s : unable to parse modelNumber : %d", __func__, rc);
						return rc;
					}
					log_info(PARSER_TAG, "%s : model : %s", __func__, delete->model);
				}

				payload_ex = phy_aws_find_json_token("smartDevices", message, payload);
				if(payload_ex)
				{
					for(int j = 0; j < payload_ex->size; j++)
					{
						smart_device = findArrayToken(j, payload_ex);
						if(smart_device)
						{
							mac_addr = phy_aws_find_json_token("macAddress", message, smart_device);
							rc = phy_aws_parse_string_value(delete->address.mac, sizeof(delete->address.mac), message, mac_addr);
							if(ESP_OK != rc)
							{
								log_error(PARSER_TAG, "%s : unable to parse macAddress : %d", __func__, rc);
								return rc;
							}
							log_info(PARSER_TAG, "%s : macAddress : %s", __func__, delete->address.mac);
						}
					}
				}
			}
		}
	}
	return rc;
}

/**
 * @fn int JSON_Parse_Request_Actions(char *message, jsmntok_t *tokens, request_t *request)
 * @brief Parses the request message and retrieves the request information.
 *
 * This function parses a JSON formatted request message and retrieves the replace
 * information present in the message. The retrieved information is stored in the
 * provided request_t structure.
 *
 * @param message A pointer to the request message.
 * @param tokens A pointer to an array of jsmntok_t tokens generated by the JSON parser.
 * @param request A pointer to the request_t structure where the retrieved information will be stored.
 * @return An integer indicating the success status of the function. Returns 0 on
 *         success, -1 otherwise.
 */
int JSON_Parse_Request_Actions(char *message, jsmntok_t *tokens, request_t *request)
{
	int rc = ESP_OK;
	jsmntok_t *bodytok, *actions_tok, *actiontok, *actiontok_ex, *payloadstok, *payloadtok, *payloadtok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		actions_tok = phy_aws_find_json_token("actions", message, bodytok);
		if(actions_tok)
		{
			for(int i = 0; i < actions_tok->size; i++)
			{
				actiontok = findArrayToken(i, actions_tok);
				if(actiontok)
				{
					actiontok_ex = phy_aws_find_json_token("action", message, actiontok);
					if(actiontok_ex)
					{
						rc = phy_aws_parse_string_value(request->body.action[i].name, sizeof(request->body.action[i].name), message, actiontok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : action : %s", __func__, request->body.action[i].name);

						if(strcmp(request->body.action[i].name, "on") == ESP_OK)
						{
							request->body.numActions++;
						}
						else if(strcmp(request->body.action[i].name, "off") == ESP_OK)
						{
							request->body.numActions++;
						}
						else if((strcmp(request->body.action[i].name, "moveToLevel") == ESP_OK)
						|| (strcmp(request->body.action[i].name, "moveToLevelWithOnOff") == ESP_OK))
						{
							payloadstok = phy_aws_find_json_token("payloads", message, actiontok);
							if(payloadstok)
							{
								for(int j = 0; j < payloadstok->size; j++)
								{
									uint8_t numData = 0;
									payloadtok = findArrayToken(j, payloadstok);
									if(payloadtok)
									{
										payloadtok_ex = phy_aws_find_json_token("level", message, payloadtok);
										if(payloadtok_ex)
										{
											strcpy(request->body.action[i].payload[j].data[numData].name, "level");
											rc = phy_aws_pare_integer_8_bits((uint8_t*) &request->body.action[i].payload[j].data[numData].value,
											message, payloadtok_ex);
											if(ESP_OK != rc)
											{
												log_error(PARSER_TAG, "%s : unable to parse level : %d", __func__, rc);
												return rc;
											}
											log_info(PARSER_TAG, "%s : level : %d", __func__,
											(uint8_t ) request->body.action[i].payload[j].data[numData].value);
										}

										numData++;
										payloadtok_ex = phy_aws_find_json_token("time", message, payloadtok);
										if(payloadtok_ex)
										{
											strcpy(request->body.action[i].payload[j].data[numData].name, "time");
											rc = phy_aws_pare_integer_16_bits((int16_t*) &request->body.action[i].payload[j].data[numData].value, message,
											payloadtok_ex);
											if(ESP_OK != rc)
											{
												log_error(PARSER_TAG, "%s : unable to parse timeOut : %d", __func__, rc);
												return rc;
											}
											log_info(PARSER_TAG, "%s : timeOut : %d", __func__,
											(uint16_t ) request->body.action[i].payload[j].data[numData].value);
										}

										numData++;
										request->body.action[i].payload[j].numData = numData;
									}
								}
							}
							request->body.numActions++;
						}
						else
						{
							return ESP_FAIL;
						}
					}
				}
			}
		}
	}
	return rc;
}
/**
 * @fn int JSON_Parse_Request_Replace(char *message, jsmntok_t *tokens, replace_t *replace)
 * @brief Parses the replace smart device message and retrieves the replace information.
 *
 * This function parses a JSON formatted request message and retrieves the actions
 * information present in the message. The retrieved information is stored in the
 * provided replace_t structure.
 *
 * @param message A pointer to the request message.
 * @param tokens A pointer to an array of jsmntok_t tokens generated by the JSON parser.
 * @param replace A pointer to the request_t structure where the retrieved information will be stored.
 * @return An integer indicating the success status of the function. Returns 0 on
 *         success, -1 otherwise.
 */
int JSON_Parse_Request_Replace(char *message, jsmntok_t *tokens, replace_t *replace)
{
	int rc = ESP_FAIL;
	jsmntok_t *bodytok, *caps_tok, *captok, *captok_ex, *payloadstok, *payloadtok, *payloadtok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		payloadstok = phy_aws_find_json_token("payloads", message, bodytok);
		if(payloadstok)
		{
			for(int i = 0; i < payloadstok->size; i++)
			{
				payloadtok = findArrayToken(i, payloadstok);
				if(payloadtok)
				{
					payloadtok_ex = phy_aws_find_json_token("supportedDeviceTypeName", message, payloadtok);
					if(payloadtok_ex)
					{
						rc = phy_aws_parse_string_value(replace->supportedDeviceTypeName, sizeof(replace->supportedDeviceTypeName), message, payloadtok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : supportedDeviceTypeName : %s", __func__, replace->supportedDeviceTypeName);

						payloadtok_ex = phy_aws_find_json_token("supportedDeviceLoadType", message, payloadtok);
						if(payloadtok_ex)
						{
							rc = phy_aws_parse_string_value(replace->supportedDeviceLoadType, sizeof(replace->supportedDeviceLoadType), message, payloadtok_ex);
							if(ESP_OK != rc)
							{
								log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
								// return rc;
							}
							log_info(PARSER_TAG, "%s : supportedDeviceLoadType : %s", __func__, replace->supportedDeviceLoadType);
						}

						caps_tok = phy_aws_find_json_token("configuredCapabilities", message, payloadtok);
						if(caps_tok)
						{
							for(int j = 0; j < caps_tok->size; j++)
							{
								captok = findArrayToken(j, caps_tok);
								if(captok)
								{
									captok_ex = phy_aws_find_json_token("capabilityName", message, captok);
									if(captok_ex)
									{
										rc = phy_aws_parse_string_value(replace->capability[j].capabilityName, sizeof(replace->capability[j].capabilityName),
										message, captok_ex);
										if(ESP_OK != rc)
										{
											log_error(PARSER_TAG, "%s : unable to parse name : %d", __func__, rc);
											return rc;
										}
										replace->numCapabilities++;
										log_info(PARSER_TAG, "%s : capabilityName : %s", __func__, replace->capability[j].capabilityName);
									}
								}
								else
								{
									return ESP_FAIL;
								}
							}
						}
						else
						{
							return ESP_FAIL;
						}
					}
					else
					{
						return ESP_FAIL;
					}
				}
				else
				{
					return ESP_FAIL;
				}
			}
		}
		else
		{
			return ESP_FAIL;
		}
	}
	return rc;
}

#if ENERGY_CALIBRATION
/**
 * @fn int JSON_Parse_Request_Energy_Monitor_Calibration(char *message, jsmntok_t *tokens, request_t *request)
 * @brief Parses a JSON message to get energy monitor calibration.
 *
 * This function takes a JSON message and its tokens and parses it to get energy monitor calibration.
 *
 * @param message The JSON message.
 * @param tokens The JSON tokens.
 * @param request The request data structure to be populated with the parsed data.
 * @return Returns 0 on success, otherwise returns an error code.
 */
int JSON_Parse_Request_Energy_Monitor_Calibration(char *message, jsmntok_t *tokens, request_t *request)
{
	int rc = ESP_OK;
	jsmntok_t *bodytok, *actions_tok, *actiontok, *actiontok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		actions_tok = phy_aws_find_json_token("actions", message, bodytok);
		if(actions_tok)
		{
			for(int i = 0; i < actions_tok->size; i++)
			{
				actiontok = findArrayToken(i, actions_tok);
				if(actiontok)
				{
					actiontok_ex = phy_aws_find_json_token("action", message, actiontok);
					if(actiontok_ex)
					{
						rc = phy_aws_parse_string_value(request->body.action[i].name, sizeof(request->body.action[i].name), message, actiontok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : action : %s", __func__, request->body.action[i].name);

						if(strcmp(request->body.action[i].name, "stopEnergyCalibration") == ESP_OK)
						{
							return rc;
						}
						else if(strcmp(request->body.action[i].name, "startEnergyCalibration") == ESP_OK)
						{
							return rc;
						}
						else
						{
							return ESP_FAIL;
						}
					}
				}
			}
		}
	}
	return rc;
}
/**
 * @fn int JSON_Parse_Request_Energy_Monitor(char *message, jsmntok_t *tokens, request_t *request)
 * @brief Parses the Energy Monitor data from the JSON request message and stores it in the request_t struct.
 * 
 * This function takes a JSON message and its tokens and parses it to get energy monitor calibration.
 * @param message The JSON message.
 * @param tokens The JSON tokens.
 * @param request The request data structure to be populated with the parsed data.
 * @return Returns 0 on success, otherwise returns an error code.
 */
int JSON_Parse_Request_Energy_Monitor(char *message, jsmntok_t *tokens, request_t *request)
{
	int rc = ESP_OK;
	jsmntok_t *bodytok, *actions_tok, *actiontok, *actiontok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		actions_tok = phy_aws_find_json_token("actions", message, bodytok);
		if(actions_tok)
		{
			for(int i = 0; i < actions_tok->size; i++)
			{
				actiontok = findArrayToken(i, actions_tok);
				if(actiontok)
				{
					actiontok_ex = phy_aws_find_json_token("action", message, actiontok);
					if(actiontok_ex)
					{
						rc = phy_aws_parse_string_value(request->body.action[i].name, sizeof(request->body.action[i].name), message, actiontok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : action : %s", __func__, request->body.action[i].name);

						if(strcmp(request->body.action[i].name, "enableEnergyMonitoring") == ESP_OK)
						{
							return rc;
						}
						else if(strcmp(request->body.action[i].name, "disableEnergyMonitoring") == ESP_OK)
						{
							return rc;
						}
						else
						{
							return ESP_FAIL;
						}
					}
				}
			}
		}
	}
	return rc;
}
#endif /* ENERGY_CALIBRATION */

/**
 * @fn int JSON_Parse_Request_Fan_Calibration(char *message, jsmntok_t *tokens, request_t *request)
 * @brief Parses the JSON request message for fan calibration.
 *
 * This function parses the JSON request message for fan calibration and populates the request
 * structure with the appropriate values.
 *
 * @param message The JSON request message to parse.
 * @param tokens An array of JSON tokens parsed from the message.
 * @param request Pointer to the request structure to populate.
 *
 * @return Returns 0 on success, -1 on failure.
 */
int JSON_Parse_Request_Fan_Calibration(char *message, jsmntok_t *tokens, request_t *request)
{
	int rc = ESP_OK;
	jsmntok_t *bodytok, *actions_tok, *actiontok, *actiontok_ex, *payloadstok, *payloadtok, *payloadtok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		actions_tok = phy_aws_find_json_token("actions", message, bodytok);
		if(actions_tok)
		{
			for(int i = 0; i < actions_tok->size; i++)
			{
				actiontok = findArrayToken(i, actions_tok);
				if(actiontok)
				{
					actiontok_ex = phy_aws_find_json_token("action", message, actiontok);
					if(actiontok_ex)
					{
						rc = phy_aws_parse_string_value(request->body.action[i].name, sizeof(request->body.action[i].name), message, actiontok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : action : %s", __func__, request->body.action[i].name);

						if(strcmp(request->body.action[i].name, "startCalibration") == ESP_OK)	//START CALIBRATION
						{
							payloadstok = phy_aws_find_json_token("payloads", message, actiontok);
							if(payloadstok)
							{
								for(int j = 0; j < payloadstok->size; j++)
								{
									uint8_t numData = 0;
									payloadtok = findArrayToken(j, payloadstok);
									if(payloadtok)
									{
										payloadtok_ex = phy_aws_find_json_token("numberOfFanRegulatorSteps", message, payloadtok);
										if(payloadtok_ex)
										{
											strcpy(request->body.action[i].payload[j].data[numData].name, "numberOfFanRegulatorSteps");
											rc = phy_aws_pare_integer_8_bits((uint8_t*) &request->body.action[i].payload[j].data[numData].value,
											message, payloadtok_ex);
											if(ESP_OK != rc)
											{
												log_error(PARSER_TAG, "%s : unable to parse level : %d", __func__, rc);
												return rc;
											}
											log_info(PARSER_TAG, "%s : level : %d %d%d", __func__,
											(uint8_t ) request->body.action[i].payload[j].data[numData].value, i, j);
										}

										numData++;
										payloadtok_ex = phy_aws_find_json_token("calibrationStep", message, payloadtok);
										if(payloadtok_ex)
										{
											strcpy(request->body.action[i].payload[j].data[numData].name, "calibrationStep");
											rc = phy_aws_pare_integer_8_bits((uint8_t*) &request->body.action[i].payload[j].data[numData].value,
											message, payloadtok_ex);
											if(ESP_OK != rc)
											{
												log_error(PARSER_TAG, "%s : unable to parse level : %d", __func__, rc);
												return rc;
											}
											log_info(PARSER_TAG, "%s : level : %d %d%d", __func__,
											(uint8_t ) request->body.action[i].payload[j].data[numData].value, i, j);
										}

										numData++;
										payloadtok_ex = phy_aws_find_json_token("time", message, payloadtok);
										if(payloadtok_ex)
										{
											strcpy(request->body.action[i].payload[j].data[numData].name, "time");
											rc = phy_aws_pare_integer_16_bits((int16_t*) &request->body.action[i].payload[j].data[numData].value, message,
											payloadtok_ex);
											if(ESP_OK != rc)
											{
												log_error(PARSER_TAG, "%s : unable to parse timeOut : %d", __func__, rc);
												return rc;
											}
											log_info(PARSER_TAG, "%s : timeOut : %d %d%d", __func__,
											(uint16_t ) request->body.action[i].payload[j].data[numData].value, i, j);
										}

										numData++;
										request->body.action[i].payload[j].numData = numData;
									}
								}
							}
							request->body.numActions++;
						}
						else if(strcmp(request->body.action[i].name, "stopCalibration") == ESP_OK)	//STOP CALIBRATION
						{
							request->body.numActions++;
						}
						else if(strcmp(request->body.action[i].name, "finishCalibration") == ESP_OK)	//STOP CALIBRATION
						{
							request->body.numActions++;
						}
						else if(strcmp(request->body.action[i].name, "cancelCalibration") == ESP_OK)	//STOP CALIBRATION
						{
							request->body.numActions++;
						}
						else
						{
							return ESP_FAIL;
						}
					}
				}
			}
		}
	}
	return rc;
}

/**
 * @fn int JSON_Parse_Smart_Device_Configuration_Message(char *message, jsmntok_t *tokens, request_t *request)
 * @brief Parses the JSON request message for smart device configuration.
 *
 * This function parses the JSON request message for smart device configuration and populates the request
 * structure with the appropriate values.
 *
 * @param message The JSON request message to parse.
 * @param tokens An array of JSON tokens parsed from the message.
 * @param request Pointer to the request structure to populate.
 *
 * @return Returns 0 on success, -1 on failure.
 */
int JSON_Parse_Smart_Device_Configuration_Message(char *message, jsmntok_t *tokens, request_t *request)
{
	int rc = ESP_OK;
	jsmntok_t *bodytok, *actions_tok, *actiontok, *actiontok_ex;

	bodytok = phy_aws_find_json_token("body", message, tokens);
	if(bodytok)
	{
		actions_tok = phy_aws_find_json_token("actions", message, bodytok);
		if(actions_tok)
		{
			for(int i = 0; i < actions_tok->size; i++)
			{
				actiontok = findArrayToken(i, actions_tok);
				if(actiontok)
				{
					actiontok_ex = phy_aws_find_json_token("action", message, actiontok);
					if(actiontok_ex)
					{
						rc = phy_aws_parse_string_value(request->body.action[i].name, sizeof(request->body.action[i].name), message, actiontok_ex);
						if(ESP_OK != rc)
						{
							log_error(PARSER_TAG, "%s : unable to parse action : %d", __func__, rc);
							return rc;
						}
						log_info(PARSER_TAG, "%s : action : %s", __func__, request->body.action[i].name);

						if(strcmp(request->body.action[i].name, "getDeviceConfigurations") == ESP_OK)
						{
							return rc;
						}
						else
						{
							return ESP_FAIL;
						}
					}
				}
			}
		}
	}
	return rc;
}

/**************************************************************************************************
 *  @brief Parses a JSON request message and executes the corresponding action.
 **************************************************************************************************/
void JSON_Parse_Request_Message(char *message, uint16_t len)
{
	int numTokens;
	int rc = ESP_OK;
	jsmn_parser parser;
	jsmntok_t tokens[128] = { 0 };

	//esp_log_level_set(TAG, ESP_LOG_ERROR);

	jsmn_init(&parser);
	numTokens = jsmn_parse(&parser, (const char*) message, len, tokens, 128);
	if(numTokens < 0)
	{
		log_error(PARSER_TAG, "Failed to parse json : %d", numTokens);
		JSON_Compose_Response_Error(BAD_REQUEST, NULL);
		return;
	}

	headers_t headers = { 0 };
	rc = JSON_Parse_Request_Header(message, tokens, &headers);
	if(rc != ESP_OK)
	{
		log_error(PARSER_TAG, "Failed to parse Headers");
		JSON_Compose_Response_Error(NOT_FOUND, "headers");
		return;
	}

	if(strcmp(headers.intent, "delete") == ESP_OK)
	{
		delete_t delete = { 0 };
		delete.headers = headers;
		rc = JSON_Parse_Request_Delete(message, tokens, &delete);
		if(rc == ESP_OK)
		{
			Action_Device_Delete(&delete);
		}
	}
	else
	{
		url_t url;
		rc = JSON_Parse_Request_URL(message, tokens, &url);
		if(rc != ESP_OK)
		{
			log_error(PARSER_TAG, "Failed to parse url");
			if(rc < 0)
				JSON_Compose_Response_Error(NOT_FOUND, "url");
			else
				JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, "url");
			return;
		}

		if(strcmp(headers.intent, "powerControl") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Request_Actions(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Device_Control(&request);
			}
		}
		else if(strcmp(headers.intent, "levelControl") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Request_Actions(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Device_Control(&request);
			}
		}
		else if(strcmp(headers.intent, "remove") == ESP_OK)
		{
			remove_t remove = { 0 };
			remove.url = url;
			remove.headers = headers;
			Action_Device_Remove(&remove);
		}
		else if(strcmp(headers.intent, "replace") == ESP_OK)
		{
			replace_t replace = { 0 };
			replace.url = url;
			replace.headers = headers;
			rc = JSON_Parse_Request_Replace(message, tokens, &replace);
			if(rc == ESP_OK)
			{
				Action_Device_Replace(&replace);
			}
			else
			{
				JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, headers.intent);
			}
		}
#if ENERGY_CALIBRATION
		else if(strcmp(headers.intent, "energyMonitorCalibrate") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Request_Energy_Monitor_Calibration(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Energy_Monitor_Calibration_Request(&request);
			}
			else
			{
				JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, headers.intent);
			}
		}
		else if(strcmp(headers.intent, "energyMonitor") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Request_Energy_Monitor(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Energy_Monitor_Request(&request);
			}
			else
			{
				JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, headers.intent);
			}

		}
#endif /* ENERGY_CALIBRATION */
		else if(strcmp(headers.intent, "fanRegulatorCalibrate") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Request_Fan_Calibration(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Fan_Regulator_Calibration(&request);
			}
		}
		else if(strcmp(headers.intent, "smartDeviceConfigure") == ESP_OK)
		{
			request_t request = { 0 };
			request.url = url;
			request.headers = headers;
			rc = JSON_Parse_Smart_Device_Configuration_Message(message, tokens, &request);
			if(rc == ESP_OK)
			{
				Action_Get_Device_Configuration_Request(&request);
			}
			else
			{
				JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, headers.intent);
			}
		}
		else
		{
			JSON_Compose_Response_Error(METHOD_NOT_ALLOWED, headers.intent);
		}
	}
}

