"""Steps for the authentication (US01, US02) and style preferences (US06) features."""
import os

from behave import given, then, when


@when('a visitor registers with only the name "{name}"')
def step_register_incomplete(context, name):
    context.response = context.request("POST", "/api/v1/auth/register", {"name": name})


@when('a user logs in with the e-mail "{email}" and no password')
def step_login_without_password(context, email):
    context.response = context.request("POST", "/api/v1/auth/login", {"email": email})


@when("the test user logs in with valid credentials")
def step_login_valid(context):
    context.response = context.request("POST", "/api/v1/auth/login", {
        "email": os.environ["TEST_USER_EMAIL"],
        "password": os.environ["TEST_USER_PASSWORD"],
    })


@when("the test user logs in with an incorrect password")
def step_login_incorrect(context):
    context.response = context.request("POST", "/api/v1/auth/login", {
        "email": os.environ["TEST_USER_EMAIL"],
        "password": os.environ["TEST_USER_PASSWORD"] + "-incorrect",
    })


@then("the login is rejected")
def step_login_rejected(context):
    assert context.response.status in (400, 401), f"Expected 400/401, got {context.response.status}"
    assert "access_token" not in (context.response.json or {}), "A session was returned"


@when("the user requests the current account")
def step_current_account(context):
    context.response = context.request("GET", "/api/v1/auth/me", token=context.token)


def _current_user_id(context):
    response = context.request("GET", "/api/v1/auth/me", token=context.token)
    assert response.status == 200, f"Could not read the current account: {response.status}"
    return response.json["id"]


def _preferences(styles, colors):
    return {"preferredStyles": styles, "preferredColors": colors,
            "avoidedColors": [], "preferredCategories": []}


@when('the user requests the style preferences of the user "{user_id}"')
def step_preferences_of(context, user_id):
    context.response = context.request("GET", f"/api/v1/profiles/{user_id}/preferences", token=context.token)


@when('the user saves the preferred styles "{style}" and the preferred colors "{color}"')
@given('the user has saved the preferred styles "{style}" and the preferred colors "{color}"')
def step_save_preferences(context, style, color):
    user_id = _current_user_id(context)
    context.response = context.request("PUT", f"/api/v1/profiles/{user_id}/preferences",
                                       _preferences([style], [color]), token=context.token)


@when("the user requests the own style preferences")
def step_own_preferences(context):
    user_id = _current_user_id(context)
    context.response = context.request("GET", f"/api/v1/profiles/{user_id}/preferences", token=context.token)


@when("the user saves preferences without the preferred colors")
def step_save_incomplete_preferences(context):
    user_id = _current_user_id(context)
    body = _preferences(["casual"], ["blue"])
    del body["preferredColors"]
    context.response = context.request("PUT", f"/api/v1/profiles/{user_id}/preferences", body, token=context.token)


@then('the saved preferences include the style "{style}"')
def step_preferences_include(context, style):
    body = context.response.json or {}
    preferences = body.get("preferences", body)
    assert style in preferences.get("preferredStyles", []), context.response.text[:300]
