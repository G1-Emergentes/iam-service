@US06
Feature: Style preferences
  As a Mirage user
  I want to register and update my style preferences
  So that the outfit recommendations match my personal style

  Background:
    Given the service is running

  Scenario: Preferences cannot be read without authentication
    Given the user is not authenticated
    When the user requests the style preferences of the user "11111111-1111-4111-8111-111111111111"
    Then the request is rejected as unauthenticated

  @authenticated
  Scenario: An authenticated user saves the style preferences
    Given the user is authenticated
    When the user saves the preferred styles "casual" and the preferred colors "blue"
    Then the response status is 200
    And the saved preferences include the style "casual"

  @authenticated
  Scenario: An authenticated user retrieves the saved style preferences
    Given the user is authenticated
    And the user has saved the preferred styles "minimalist" and the preferred colors "black"
    When the user requests the own style preferences
    Then the response status is 200
    And the saved preferences include the style "minimalist"

  @authenticated
  Scenario: Preferences are rejected when required lists are missing
    Given the user is authenticated
    When the user saves preferences without the preferred colors
    Then the request is rejected as invalid
