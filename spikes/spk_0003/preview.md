# Preview of SPK 0003
Open with the Markdown preview of VS Code. The sources are copies of `window.salt.puml` and `window.wireloom`.

## Salt
```plantuml
@startsalt
{+
  {* File | Edit | Help }
  {
    {T
      + All recipes
      ++ Baking
      +++ Bread
      +++ Cakes
      ++ Soups
      ++ Salads
    } |
    {
      { Name: | "Pancakes      " | Ingredient: | "eggs      " | Category: | ^Baking^ }
      { [X] Vegetarian only | [ ] Quick (under 30 min) | [Search] }
      {#
        Name | Category | Time | Servings
        Pancakes | Baking | 20 min | 4
        Banana bread | Baking | 70 min | 8
        Pumpkin soup | Soups | 45 min | 6
      }
      {/ <b>Ingredients | Steps | Notes }
      {
        200 g flour
        2 eggs
        300 ml milk
      }
      { [Edit] | [Delete] }
    }
  }
}
@endsalt
```

## Wireloom
```wireloom
window "Recipe Book":
  menubar:
    menu "File":
      menuitem "New recipe" shortcut="Ctrl+N"
    menu "Edit":
      menuitem "Copy" shortcut="Ctrl+C"
    menu "Help":
      menuitem "About"
  row:
    col 180:
      tree:
        node "All recipes":
          node "Baking" selected:
            node "Bread"
            node "Cakes"
          node "Soups"
          node "Salads"
    col fill:
      panel:
        text "(shortened, see window.wireloom)"
```
