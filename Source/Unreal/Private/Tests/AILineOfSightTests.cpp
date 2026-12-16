// Fill out your copyright notice in the Description page of Project Settings.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/AI/AILineOfSight.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Tests/CalamityTestWorld.h"

BEGIN_DEFINE_SPEC(FAILineOfSightSpec, "Calamity.AI.LineOfSight", CalamityTestFlags)
	TUniquePtr<FCalamityTestWorld> TestWorld;
	AActor* Viewer{ nullptr };
	AActor* Target{ nullptr };

	// A static cube wall (world static, blocks everything), 100 units per unit of Scale.
	AStaticMeshActor* SpawnWall(const FVector& Location, const FVector& Scale)
	{
		UStaticMesh* Cube{ LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")) };
		if (!TestNotNull(TEXT("Engine cube mesh"), Cube))
		{
			return nullptr;
		}

		const FTransform Transform{ FRotator::ZeroRotator, Location, Scale };
		AStaticMeshActor* Wall{ TestWorld->GetWorld()->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform) };
		// A static component refuses a new mesh at runtime. Movable keeps the WorldStatic collision type.
		Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Wall->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Wall->FinishSpawning(Transform);
		TestTrue(TEXT("Wall has its cube"), Wall->GetStaticMeshComponent()->GetStaticMesh() == Cube);
		return Wall;
	}
END_DEFINE_SPEC(FAILineOfSightSpec)

void FAILineOfSightSpec::Define()
{
	BeforeEach([this]()
	{
		TestWorld = MakeUnique<FCalamityTestWorld>();
		Viewer = TestWorld->SpawnMarker(FVector{ 0.0, 0.0, 100.0 });
		Target = TestWorld->SpawnMarker(FVector{ 1000.0, 0.0, 100.0 });
	});

	AfterEach([this]()
	{
		Viewer = nullptr;
		Target = nullptr;
		TestWorld.Reset();
	});

	It("sees across open ground", [this]()
	{
		TestTrue(TEXT("Line of sight"), CalamityAI::HasLineOfSight(Viewer, Target));
	});

	It("is blocked by a wall in between", [this]()
	{
		SpawnWall(FVector{ 500.0, 0.0, 100.0 }, FVector{ 0.5, 5.0, 5.0 });
		TestFalse(TEXT("Line of sight"), CalamityAI::HasLineOfSight(Viewer, Target));
	});

	It("is not blocked by a wall off to the side", [this]()
	{
		SpawnWall(FVector{ 500.0, 800.0, 100.0 }, FVector{ 0.5, 5.0, 5.0 });
		TestTrue(TEXT("Line of sight"), CalamityAI::HasLineOfSight(Viewer, Target));
	});

	It("is false for a missing viewer or target", [this]()
	{
		TestFalse(TEXT("No viewer"), CalamityAI::HasLineOfSight(nullptr, Target));
		TestFalse(TEXT("No target"), CalamityAI::HasLineOfSight(Viewer, nullptr));
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
