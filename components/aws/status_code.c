/** \file status_code.c
 *  \brief  Contain function to return status code to a response message
 */

#include <stdio.h>
#include <string.h>

#include "status_code.h"

/**************************************************************************************************
 *  @brief Generates a response message for a given HTTP status code.
 **************************************************************************************************/
void status_code_get_response_message(uint16_t status_code, const char *key, char *message)
{
	if((status_code >= INFORMATION_MSG_LEN) && (status_code < SUCCESSFULL_MSG_LEN))
	{
		switch(status_code - INFORMATION_MSG_LEN)
		{
			/* Information responses */
			case (CONTINUE_ - INFORMATION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "everything is OK and client should continue");
			break;
			case (SWITCHING_PROTOCOLS - INFORMATION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "switching to %s protocol", key);
			break;
			case (PROCESSING - INFORMATION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "wait, request is processing");
			break;

			default:
			break;
		}
	}
	else if((status_code >= SUCCESSFULL_MSG_LEN) && (status_code < REDIRECTION_MSG_LEN))
	{
		switch(status_code - SUCCESSFULL_MSG_LEN)
		{
			/* Successful responses  */
			case (OK_EVERYTHING_IS_NORMAL - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s request successful", key);
			break;
			case (CREATED - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "device %s successful", key);
			break;
			case (ACCEPTED - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s accepted", key);
			break;
			case (NON_AUTHORITATIVE_INFORMATION - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s information updated", key);
			break;
			case (NO_CONTENT - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s has no information", key);
			break;
			case (RESET_CONTENT - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "device deleted successfully");
			break;
			case (PARTIAL_CONTENT - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s has incomplete information", key);
			break;
			case (MULTI_STATUS - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s has multiple status", key);
			break;
			case (ALREADY_REPORTED - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s information already reported", key);
			break;
			case (IM_USED - SUCCESSFULL_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s reuest already processed", key);
			break;

			default:
			break;
		}
	}
	else if((status_code >= REDIRECTION_MSG_LEN) && (status_code < CLIENT_MSG_LEN))
	{
		switch(status_code - REDIRECTION_MSG_LEN)
		{
			/* Redirection messages */
			case (MULTIPLE_CHOICES - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s has multiple choices", key);
			break;
			case (MOVED_PERMANENTLY - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s moved permanently", key);
			break;
			case (FOUND - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s found", key);
			break;
			case (SEE_OTHER - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "try another %s", key);
			break;
			case (NOT_MODIFIED - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not modified", key);
			break;
			case (UNUSED - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s is no longer used", key);
			break;
			case (TEMPORARY_REDIRECT - REDIRECTION_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "temporarily redirected to %s", key);
			break;

			default:
			break;
		}
	}
	else if((status_code >= CLIENT_MSG_LEN) && (status_code < SERVER_MSG_LEN))
	{
		switch(status_code - CLIENT_MSG_LEN)
		{
			/* Client error responses */
			case (BAD_REQUEST - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "could not decode request");
			break;
			case (MUST_BE_AUTHENTICATED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s needs authentication", key);
			break;
			case (PAYMENT_REQUIRED_NOT_USED_REALLY - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "payment required");
			break;
			case (FORBIDDEN_SERVER_REFUSES_TO_GIVE_YOU_A_FILE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "unable to access the %s information", key);
			break;
			case (NOT_FOUND - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not found", key);
			break;
			case (METHOD_NOT_ALLOWED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not supported", key);
			break;
			case (NOT_ACCEPTABLE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not accepted", key);
			break;
			case (PROXY_AUTHENTICATION_REQUIRED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s must be authenticated by third-party", key);
			break;
			case (REQUEST_TIMEOUT_BROWSER_TOOK_TOO_LONG_TO_REQUEST - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s reuest timed out", key);
			break;
			case (CONFLICT - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s request conflicts with the current state", key);
			break;
			case (GONE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s permanently deleted", key);
			break;
			case (LENGTH_REQUIRED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s length required", key);
			break;
			case (PRECONDITION_FAILED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "falied preconditions for %s", key);
			break;
			case (REQEUST_ENTITY_TOO_LARGE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "too large %s", key);
			break;
			case (REQEUST_URL_TOO_LARGE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "too long url");
			break;
			case (UNSUPPORTED_MEDIA_TYPE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not supported", key);
			break;
			case (REQUEST_RANGE_NOT_SATISFIABLE - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s must be in range", key);
			break;
			case (EXPECTATION_FAILED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s expectation failed", key);
			break;
			case (UNPROCESSABLE_ENTITY - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "unable to process %s request", key);
			break;
			case (LOCKED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "access had locked for %s", key);
			break;
			case (FAILED_DEPENDENCY - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s has dependancy", key);
			break;
			case (UPGRADE_REQUIRED - CLIENT_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s must be updated", key);
			break;

			default:
			break;
		}
	}
	else if((status_code >= SERVER_MSG_LEN) && (status_code < UNKNOWN_MSG_LEN))
	{
		switch(status_code - SERVER_MSG_LEN)
		{
			/* Server error responses */
			case (INTERNAL_SERVER_ERROR - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "failed to process %s request", key);
			break;
			case (NOT_IMPLEMENTED - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not implemented", key);
			break;
			case (BAD_GATEWAY - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "invalid response");
			break;
			case (SERVICE_UNAVAILABLE_TOO_BUSY_TO_RESPOND_TO_A_CLIENT - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "busy, unable to process %s request", key);
			break;
			case (GATEWAY_TIMEOUT - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s request timed out", key);
			break;
			case (HTTP_VERSION_NOT_SUPPORTED - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not supported by device", key);
			break;
			case (VARIANT_ALSO_NEGOTIATES - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s might be nigotiate", key);
			break;
			case (INSUFFICIENT_STORAGE - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "insufficient storage");
			break;
			case (NOT_EXTENDED - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s not extended", key);
			break;
			case (NETWORK_AUTHENTICATION_REQUIRED - SERVER_MSG_LEN):
				snprintf(message, MSG_STR_LEN, "%s must required network authentication", key);
			break;

			default:
			break;
		}
	}
}
