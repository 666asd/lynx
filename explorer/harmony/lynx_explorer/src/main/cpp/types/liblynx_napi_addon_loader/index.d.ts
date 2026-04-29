export const requireNodeAddon: (env: number[], addonName: string) => void;
export const putEnvByToken: (tokenId: number, env: number[]) => void;
export const removeEnvByToken: (tokenId: number) => void;
export const requireNodeAddonByToken: (tokenId: number, addonName: string) => void;
