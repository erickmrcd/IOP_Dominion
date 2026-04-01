# Game Modes

La rama del organizador comparte exactamente los mismos modos logicos que la rama principal.

## Modos

- `DOMINATION_SIMPLE`
- `CONQUEST_SUPERIORITY`
- `KING_OF_THE_HILL`
- `RUSH_OR_SECTOR`

## Papel del organizador respecto a los modos

- selecciona el modo en el draft
- anuncia configuracion compatible
- observa el estado global derivado
- no sustituye la logica local de cada nodo de campo

## Estado real

- selector preparado
- presentacion HMI preparada
- deriva global compatible con `game_mode_engine`
- algunas reglas avanzadas siguen siendo base estructural y no producto cerrado
