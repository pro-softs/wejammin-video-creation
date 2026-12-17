export type StateActionType =
  | {
      type: 'update-login-state';
      isLoggedIn: boolean;
    }
  | {
      type: 'update-logout-state';
      logout: boolean;
    };
