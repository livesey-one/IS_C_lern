import math
import random


class Skill:
    def __init__(self, name, damage):
        self.name = name
        self.damage = damage

    def __repr__(self):
        return f"Skill('{self.name}', {self.damage})"


class Enemy:
    def __init__(self, name="Враг", health=100, damage=10):
        self.name = name
        self.level = 1
        self.__health = health
        self.max_health = health
        self.__damage = damage
        self.damage_chance = 0

    def set_health(self, new_health):
        self.__health = max(0, min(self.max_health, new_health))

    def get_health(self):
        return self.__health

    def set_damage(self, new_damage=None):
        if new_damage is not None:
            self.__damage = max(0, new_damage)
        return self.__damage

    def get_damage(self):
        return self.__damage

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

    def recive_damage(self, damage):
        minus_uron = self.change_damage_chance()
        itog_uron = max(0, damage - minus_uron)
        self.__health = max(0, self.__health - itog_uron)
        return self.__health

    def hit(self):
        return self.__damage

    def heal(self):
        self.__health = min(self.max_health, self.__health + 20)
        return self.__health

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


class Minion(Enemy):
    def __init__(self, name="Прислужник", max_step_count=3):
        super().__init__(name, health=5, damage=5)
        self.step_count = 0
        self.max_step_count = max_step_count

    def hit(self):
        if self.step_count < self.max_step_count:
            self.step_count += 1
            return super().hit()
        return 0

    def __repr__(self):
        return f"Minion('{self.name}', ХП={self.get_health()}, ходы={self.step_count}/{self.max_step_count})"


class Skeleton(Enemy):
    def __init__(self, name="Скелет"):
        super().__init__(name, health=55, damage=1)
        self.__magic_spell = [
            Skill("Призыв прислужника", 0),
            Skill("Огненный шар", 15),
            Skill("Проклятие", 10),
        ]
        self.__physics_spell = [
            Skill("Удар мечом", 8),
            Skill("Толчок", 4),
        ]
        self.minions = []

    def spell_magic_skill(self, name):
        for s in self.__magic_spell:
            if s.name == name:
                if name == "Призыв прислужника":
                    self.call_minion()
                return s.damage
        return 0

    def call_minion(self, name="Прислужник"):
        m = Minion(name)
        self.minions.append(m)
        return m

    def kill_minion(self, name):
        for m in self.minions:
            if m.name == name:
                self.minions.remove(m)
                break


if __name__ == "__main__":
    boss = Skeleton("Скелет-босс")
    print(boss.name, "ХП:", boss.get_health(), "Урон:", boss.hit())

    print("ХП после удара 35:", boss.recive_damage(35))
    print("Сколько заблочило:", boss.damage_chance)

    print("Огненный шар:", boss.spell_magic_skill("Огненный шар"))
    print("Призыв:", boss.spell_magic_skill("Призыв прислужника"))
    boss.call_minion("Мелкий")
    print("Прислужники:", boss.minions)

    m1 = boss.minions[0]
    print("Удары прислужника:", m1.hit(), m1.hit(), m1.hit(), m1.hit())

    boss.kill_minion("Прислужник")
    print("Осталось прислужников:", len(boss.minions))
