import {AppStateActionType, AppStateType} from 'types/state';

export function AppStateReducer(
  state: AppStateType,
  action: AppStateActionType,
): AppStateType {
  switch (action.type) {
    case 'update-login-state': {
      return {...state, login: action.isLoggedIn};
    }
    default: {
      return state;
    }
  }
}
