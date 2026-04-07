/** @file json_parser.h
 * @brief Json Parsing of Smart Device Request / Responses.
 * @details The json_parser.h file contains declarations for functions that are used for parsing JSON data.
 *  It includes functions for parsing JSON objects, arrays, and primitive values, as well as for error handling and memory
 *  allocation. This header file is typically used in conjunction with json_parser.c implementation file to handle incoming
 *  JSON messages in an application
 */
#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <stdint.h>

/*! 
 *  @fn void JSON_Parse_Request_Message(char *message, uint16_t len)
 *  @brief Parses a JSON request message and executes the corresponding action.
 *  
 *  This function parses a JSON request message, extracts the necessary information, and executes the corresponding action.
 *  The function handles both GET and POST requests, and it is assumed that the message follows a specific JSON format.
 * 
 *  @param message A pointer to the JSON message to be parsed.
 *  @param len The length of the JSON message in bytes.
 *
 *  @remark Function does not return anything.
 */
void JSON_Parse_Request_Message(char *messgage, uint16_t len);

#endif /* JSON_PARSER_H */

