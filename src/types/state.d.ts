export type AppStateActionType =
  | {
      type: 'update-login-state';
      isLoggedIn: boolean;
    }
  | {
      type: 'update-logout-state';
      logout: boolean;
    };

export type AppStateDispatchType = (action: AppStateActionType) => void;

export type AppStateType = {
  login: boolean;
  token?: string;
};
