import math
import random


class Enemy:
    def __init__(self, name, health=100, damage=10):
        self.name = name
        self.level = 1
        self.health = health
        self.max_health = health
        self.damage = damage
        self.damage_chance = 0

    def change_damage_chance(self):
        choise_var = random.randint(1, 3)
        if choise_var == 1:
            var_damage = random.randrange(1, 10)
        elif choise_var == 2:
            var_damage = random.randrange(10, 20)
        else:
            var_damage = random.randrange(20, 30)

        self.damage_chance = var_damage
        return self.damage_chance

    def get_damage(self, damage):
        minus_uron = self.change_damage_chance()
        itog_uron = max(0, damage - minus_uron)
        self.health = max(0, self.health - itog_uron)
        return self.health

    def hit(self):
        return self.damage

    def heal(self):
        self.health = min(self.max_health, self.health + 20)
        return self.health

    @classmethod
    def create_skeleton(cls):
        skelet = cls("Скелет прислужник", 15, 20)
        skelet.level = 5
        return skelet

    @staticmethod
    def calculate_damage_streak(current_health, damage):
        if current_health <= 0:
            return 0
        if damage <= 0:
            raise ValueError("Урон должен быть больше 0")
        return math.ceil(current_health / damage) - 1


if __name__ == "__main__":
    orc = Enemy("Орк", 100, 15)
    print("Урон орка:", orc.hit())
    print("Хп после удара на 40:", orc.get_damage(40))
    print("Сбросили урона:", orc.damage_chance)
    print("После хила:", orc.heal())

    sk = Enemy.create_skeleton()
    print(sk.name, sk.level, sk.health, sk.damage)

    print(Enemy.calculate_damage_streak(100, 20))
    print(Enemy.calculate_damage_streak(100, 33))
