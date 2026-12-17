import {AppStateReducer} from '@reducers/appReducer';
import {AppStateType} from 'types/state';
import {AppStateContexts, AppStateDispatchContext} from 'contexts/appContext';
import React from 'react';

type AppStateProviderPropsType = {
  children: React.ReactNode;
};

const initialState: AppStateType = {
  login: false,
  token: undefined,
};
export function AppStateProvider({children}: AppStateProviderPropsType) {
  // @ts-ignore
  const [state, dispatch] = React.useReducer(AppStateReducer, {
    ...initialState,
  });

  return (
    <AppStateContexts.Provider value={state}>
      <AppStateDispatchContext.Provider value={dispatch}>
        {children}
      </AppStateDispatchContext.Provider>
    </AppStateContexts.Provider>
  );
}
