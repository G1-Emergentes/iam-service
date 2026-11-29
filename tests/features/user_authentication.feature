@US01 @US02
Feature: User authentication
  As a Mirage user
  I want to register and log in with my account
  So that I can access my personal digital closet

  Background:
    Given the service is running

  Scenario: Health check of the IAM service
    When the health endpoint is requested
    Then the response status is 200

  Scenario: Registration is rejected when the e-mail and password are missing
    When a visitor registers with only the name "Ana"
    Then the request is rejected as invalid

  Scenario: Login is rejected when the password is missing
    When a user logs in with the e-mail "ana@example.com" and no password
    Then the request is rejected as invalid

  Scenario: The current account cannot be read without authentication
    Given the user is not authenticated
    When the user requests the current account
    Then the request is rejected as unauthenticated

  @live_credentials
  Scenario: Successful login with valid credentials
    When the test user logs in with valid credentials
    Then the response status is 200
    And the response contains the field "access_token"
    And the response contains the field "refresh_token"

  @live_credentials
  Scenario: Login with an incorrect password
    When the test user logs in with an incorrect password
    Then the login is rejected

  @authenticated
  Scenario: An authenticated user reads the current account
    Given the user is authenticated
    When the user requests the current account
    Then the response status is 200
    And the response contains the field "id"
    And the response contains the field "email"
